Write-Host "=== 清理环境变量 ==="

$env:IDF_PATH = "D:\esp-idf\espidf"
$env:PYTHON = "D:\esp-idf\Espressif\python_env\idf5.5_py3.13_env\Scripts\python.exe"

$originalPath = $env:PATH
$env:PATH = ""
$env:PATH += "D:\esp-idf\Espressif\tools\cmake\3.30.2\bin;"
$env:PATH += "D:\esp-idf\Espressif\tools\ninja\1.12.1;"
$env:PATH += "D:\esp-idf\Espressif\tools\xtensa-esp32s3-elf\esp-12.2.0_20230208\bin;"
$env:PATH += "D:\esp-idf\Espressif\python_env\idf5.5_py3.13_env\Scripts;"
$env:PATH += "C:\Windows\System32;"
$env:PATH += "C:\Windows;"

Write-Host "PYTHON: $env:PYTHON"
Write-Host "IDF_PATH: $env:IDF_PATH"

Write-Host "`n=== 开始构建 ==="
& $env:PYTHON "$env:IDF_PATH\tools\idf.py" clean build