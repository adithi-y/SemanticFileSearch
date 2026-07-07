# Use a Windows Server Core base image for Windows container builds
FROM mcr.microsoft.com/windows/servercore:ltsc2022

SHELL ["powershell", "-NoProfile", "-Command", "$ErrorActionPreference = 'Stop';"]

# Install Chocolatey
RUN Set-ExecutionPolicy Bypass -Scope Process -Force; \
    [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072; \
    iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))

ENV PATH="C:\\ProgramData\\chocolatey\\bin;${env:PATH}"

RUN choco feature enable -n allowGlobalConfirmation; \
    choco install visualstudio2022buildtools --package-parameters "'--add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --includeOptional'" -y; \
    choco install cmake --installargs 'ADD_CMAKE_TO_PATH=System' -y; \
    choco install ninja -y; \
    choco install git -y; \
    refreshenv

WORKDIR /workspace

COPY . /workspace

RUN cmake -S . -B build -G "Ninja" -A x64
RUN cmake --build build --config Release

CMD ["C:\\workspace\\build\\semanticfilesearch.exe"]
