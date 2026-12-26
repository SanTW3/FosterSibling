"""Read-only Unreal Editor checks. Invoked by the PowerShell wrappers, never saves assets."""
import json
import os
import re
import traceback
from pathlib import Path

import unreal


def object_path(asset):
    return str(asset.package_name) + "." + str(asset.asset_name)


def validate(request):
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    registry.search_all_assets(True)
    root = request["asset_root"]
    result = {"passed": False, "mode": request["mode"], "asset_root": root, "errors": [], "warnings": [], "coverage": ""}
    if request["mode"] == "blueprints":
        assets = registry.get_assets_by_class(unreal.TopLevelAssetPath("/Script/Engine", "Blueprint"), True)
        paths = sorted(object_path(asset) for asset in assets if str(asset.package_name).startswith(root + "/"))
        # The UE commandlet reads ANSI; project asset names should remain portable ASCII.
        for path in paths:
            path.encode("ascii")
        Path(request["allow_list"]).write_text("\n".join(paths) + ("\n" if paths else ""), encoding="ascii")
        result.update(passed=True, count=len(paths), assets=paths, coverage="Project-scoped Blueprint inventory.")
        return result

    assets = list(registry.get_assets_by_path(root, True))
    result["asset_count"] = len(assets)
    if not assets:
        result["errors"].append("No assets were found under " + root)
    required = {request["map"]}
    # Include native ConstructorHelpers/LoadObject paths so hidden first-person assets and sounds are checked.
    for source in Path(request["project_root"], "Source").rglob("*.cpp"):
        required.update(re.findall(r'TEXT\(\s*"(/Game/[^"\r\n]+)"\s*\)', source.read_text(encoding="utf-8-sig")))
    result["required_assets"] = sorted(required)
    for path in sorted(required):
        if not unreal.EditorAssetLibrary.does_asset_exist(path):
            result["errors"].append("Missing required asset: " + path)

    # Load the map to expose serialized references and actor/component load failures.
    world = unreal.EditorLoadingAndSavingUtils.load_map(request["map"])
    result["map_loaded"] = world is not None
    if world is None:
        result["errors"].append("Could not load the main map: " + request["map"])

    options = unreal.AssetRegistryDependencyOptions(
        include_soft_package_references=False,
        include_hard_package_references=True,
        include_searchable_names=False,
        include_soft_management_references=False,
        include_hard_management_references=False,
    )
    pending = [request["map"].split(".")[0]]
    visited = set()
    missing = set()
    while pending:
        package = pending.pop()
        if package in visited:
            continue
        visited.add(package)
        for dependency in registry.get_dependencies(package, options) or []:
            dependency = str(dependency)
            if not dependency.startswith("/Game/"):
                continue
            if not unreal.EditorAssetLibrary.does_asset_exist(dependency):
                missing.add(dependency)
            elif dependency not in visited:
                pending.append(dependency)
    result["map_dependency_packages_checked"] = len(visited)
    result["errors"].extend("Missing map hard dependency: " + path for path in sorted(missing))

    validator_class = getattr(unreal, "EditorValidatorSubsystem", None)
    validator = unreal.get_editor_subsystem(validator_class) if validator_class else None
    if validator and hasattr(validator, "validate_assets_with_settings"):
        settings = unreal.ValidateAssetsSettings()
        settings.set_editor_property("show_if_no_failures", False)
        settings.set_editor_property("collect_per_asset_details", False)
        settings.set_editor_property("load_assets_for_validation", True)
        settings.set_editor_property("load_external_objects_for_validation", True)
        settings.set_editor_property("capture_asset_load_logs", True)
        settings.set_editor_property("capture_logs_during_validation", True)
        settings.set_editor_property("capture_warnings_during_validation_as_errors", False)
        settings.set_editor_property("validation_usecase", unreal.DataValidationUsecase.COMMANDLET)
        issues, details = validator.validate_assets_with_settings(assets, settings)
        counts = {name: int(details.get_editor_property(name)) for name in ("num_requested", "num_checked", "num_valid", "num_invalid", "num_skipped", "num_warnings", "num_unable_to_validate")}
        result["data_validation"] = {"available": True, "issue_asset_count": int(issues), **counts}
        if counts["num_invalid"]:
            result["errors"].append("Editor data validation marked %d assets invalid." % counts["num_invalid"])
        if details.get_editor_property("asset_limit_reached"):
            result["errors"].append("Editor data validation hit its asset limit.")
        result["coverage"] = "Required assets and main-map hard references checked; EditorValidatorSubsystem ran on %d selected assets (%d checked, %d unable, %d skipped)." % (len(assets), counts["num_checked"], counts["num_unable_to_validate"], counts["num_skipped"])
    else:
        result["data_validation"] = {"available": False}
        result["coverage"] = "Required assets and main-map hard references checked. EditorValidatorSubsystem unavailable; registered validators were NOT run."
        if request.get("require_data_validation"):
            result["errors"].append("EditorValidatorSubsystem is required but unavailable.")
        else:
            result["warnings"].append("EditorValidatorSubsystem unavailable; only baseline checks were performed.")
    result["passed"] = not result["errors"]
    return result


request = json.loads(Path(os.environ["FUHPUH_VALIDATION_REQUEST"]).read_text(encoding="utf-8-sig"))
try:
    report = validate(request)
except Exception:
    report = {"passed": False, "coverage": "Validation interrupted by an exception.", "errors": [traceback.format_exc()]}
Path(request["report"]).write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
for warning in report.get("warnings", []):
    unreal.log_warning("PROJECT_VALIDATION: " + warning)
for error in report.get("errors", []):
    unreal.log_error("PROJECT_VALIDATION: " + error)
if not report["passed"]:
    raise RuntimeError("PROJECT_VALIDATION FAILED; see " + request["report"])
unreal.log("PROJECT_VALIDATION PASSED: " + report["coverage"])
