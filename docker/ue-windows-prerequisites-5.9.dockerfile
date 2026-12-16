# escape=`
ARG NAMESPACE
ARG PREREQS_TAG
FROM ${NAMESPACE}/ue4-base-build-prerequisites:${PREREQS_TAG}
SHELL ["cmd", "/S", "/C"]

# UE 5.9 Wasm (web) target requires emscripten 6.0.10 exactly (Engine/Platforms/Wasm/Config/Wasm_SDK.json)
# UBT looks up the SDK via WASM_EMSDK_ROOT first, then EMSDK, then AutoSDK
ENV WASM_EMSDK_ROOT=C:\emsdk

RUN git clone --depth 1 --branch 6.0.10 https://github.com/emscripten-core/emsdk.git C:\emsdk && `
    C:\emsdk\emsdk.bat install 6.0.10 && `
    C:\emsdk\emsdk.bat activate 6.0.10 && `
    (if exist C:\emsdk\downloads rmdir /s /q C:\emsdk\downloads) && `
    (if exist C:\emsdk\.git rmdir /s /q C:\emsdk\.git)
