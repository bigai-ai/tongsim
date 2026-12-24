@echo off
echo [CLEAN] Removing generated files...

IF EXIST "%~dp0Source\TongSimProto\ThirdParty\ProtoGen" (
    rmdir /s /q "%~dp0Source\TongSimProto\ThirdParty\ProtoGen"
    echo [CLEAN] Deleted: ThirdParty\ProtoGen
)

IF EXIST "%~dp0Source\TongSimProto\Public\AutoGenStructs" (
    rmdir /s /q "%~dp0Source\TongSimProto\Public\AutoGenStructs"
    echo [CLEAN] Deleted: AutoGenStructs
)

echo [CLEAN] Done.
pause
