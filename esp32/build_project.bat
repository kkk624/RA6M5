@echo off
setlocal

set "IDF_PATH=D:\esp-idf\espidf"
set "PYTHON=D:\esp-idf\Espressif\python_env\idf5.5_py3.13_env\Scripts\python.exe"

call "%IDF_PATH%\tools\idf.py" build

endlocal