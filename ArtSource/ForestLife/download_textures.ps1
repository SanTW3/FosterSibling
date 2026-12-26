$ErrorActionPreference='Stop'
$dest='C:\Rendevouz\ForestLife\Textures'
New-Item -ItemType Directory -Path $dest -Force | Out-Null
$sources=@()
foreach($id in @('forrest_ground_01','forest_ground_04','tree_bark_03','mossy_rock','moss_wood')) {
 $meta=Invoke-RestMethod ('https://api.polyhaven.com/files/'+$id)
 foreach($kind in @('Diffuse','nor_dx','Rough')) {
  $res=if($kind -eq 'Diffuse'){'2k'}else{'1k'}
  $file=$meta.$kind.$res.jpg
  $target=Join-Path $dest ([System.IO.Path]::GetFileName($file.url))
  if(!(Test-Path $target)){Invoke-WebRequest $file.url -OutFile $target}
  if((Get-FileHash $target -Algorithm MD5).Hash.ToLower() -ne $file.md5){throw ('Checksum mismatch '+$target)}
  $sources+=@{asset=$id;map=$kind;url=$file.url;file=$target;license='CC0';source=('https://polyhaven.com/a/'+$id)}
 }
 Write-Output ('Downloaded '+$id)
}
$sources | ConvertTo-Json -Depth 5 | Set-Content 'C:\Rendevouz\ForestLife\texture_sources.json'
