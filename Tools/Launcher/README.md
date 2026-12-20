# BBAEBIUS · Windows 런처 1.1

팀원은 **팀에서 직접 받은 BBAEBIUS-Team.exe**를 실행한다. GitHub 로그인이나 별도 프로그램 설치 없이 최신 게임을 내려받는다. **게임 시작**을 누르면 배비우스 본편으로 들어간다. 스토리, 무한 도전, 고전 결투, 훈련장, 사설 대전이 모두 들어 있다.

**팀 EXE 소지자가 설치 권한을 가진다.** 신뢰하는 팀원에게만 전달한다. 공개 게시물, 공개 릴리스나 저장소에 올리지 않는다. 공개용 BBAEBIUS-Launcher.exe에는 접근 키가 없다. 공개용은 이미 설치된 게임을 시작하거나 보유한 팀 ZIP을 가져오는 용도다. 두 버전 모두 이전 GitHub 로그인 기능과 CLI 설치를 제거했다.

Windows 10·11 x64, .NET Framework 4.8 이상이 필요하다. 기본 설치 위치는 `%LOCALAPPDATA%\BBAEBIUS\Game`이다. 1.0.0은 다운로드 1.33 GB, 설치 후 1.54 GB다. 새로 설치할 때 3.1 GB 이상 여유 공간을 확보한다. Unreal Editor는 필요 없다.

실행할 때마다 최신 서명 목록을 확인한다. 끊겼을 때 다시 실행하면 검증한 지점부터 이어받는다. 네트워크가 끊기면 설치된 버전을 실행할 수 있다. 우측 상단 설정에서 설치 위치를 확인하고 파일을 검사·복구하거나 직전 버전을 실행한다. 설치한 버전이 있으면 다음 업데이트 때 그대로 둔 뒤 새 버전 검증을 마치고 전환한다.

## 검증과 배포

- Git LFS로 `Art/Gate.png`를 받는다. 런처 전용으로 생성한 일러스트다. Windows에서 PowerShell 7.4 이상을 쓴다.
- 원본 팀 ZIP은 비공개로 보관한다. 검토를 마친 ZIP과 예상 SHA-256을 `Publisher/Protect.ps1 -Zip <ZIP> -Sha256 <해시> -Output <경로>.bbpack`에 전달한다. 최초 배포자가 처음 한 번만 `-Initialize`를 추가한다. 같은 Windows 계정의 DPAPI 보호 파일을 이후 빌드에서 재사용한다. 접근 키를 프로젝트에 넣지 않는다.
- `pwsh -File Tools/Launcher/Build.ps1`은 `Saved/Delivery/Launcher-1.1/BBAEBIUS-Launcher.exe`를 만든다. `-Team`을 추가하면 별도 `Saved/Delivery/Team-1.1/BBAEBIUS-Team.exe`에 팀 권한을 포함한다. 10,000,000바이트 이상이면 빌드가 실패한다.
- 공개용 새 초안에는 공개 EXE와 .bbpack만 먼저 올린다. `Publisher/index.py --help`를 확인하고 검토한 원본 ZIP, 공개 EXE, 암호화한 팩과 공개 EXE의 GitHub 에셋 ID로 배포 목록을 만든다. 원본 ZIP의 SHA-256, 내부 파일 경로, 크기와 해시를 검토한다. `--serial`은 이전보다 큰 정수다. 런처 자체를 교체하면 `Launcher.Build`와 `--launcher-build`를 함께 올린다. 현재 배포에는 `--public-game`을 쓰지 않는다.
- 원래 서명자의 Windows 프로필에서 `Publisher/Sign.ps1 -Unsigned <목록> -Output <폴더>/BBAEBIUS-Win64.feed`를 실행한다. 공개 키는 `PublisherKey.txt`다. 서명 키는 Windows 키 저장소에만 있다. 업데이트 서명은 Windows Authenticode와 별개다.
- `Build.ps1 -Check`는 `Saved/Perf/Launcher`에 검사용 EXE를 만든다. 공개용에 `public` 인자를 주면 팀 권한이 없는지 확인한다. `-Team -Check`로 테스트용 팀 EXE를 만들고 인자로 서명된 피드 경로, .bbpack 경로, 존재하지 않는 시험 폴더를 차례대로 전달한다. 무결성 및 이어받기를 확인한다.
- 공개 EXE, 서명 목록, 암호화한 .bbpack 세 파일만 있는 릴리스를 최신으로 게시한다. 팀 검사용 EXE에 `online team <새 시험 폴더> play`를 주면 실제 네트워크로 내려받고 설치해 게임 첫 화면을 검증한다. 검사용 EXE는 배포하지 않는다.

## 보호 범위

AES-256-GCM을 1 MiB씩 적용한다. 각 레코드는 12바이트 무작위 nonce, 16바이트 인증 태그, 암호문 순서다. 원본 ZIP 해시, 구간 시작 위치, 원본 길이를 추가 인증 데이터에 묶는다. 인증을 통과한 구간만 저장한다. 전체 설치와 차등 설치 모두 각 출력 파일의 SHA-256을 대조한다. 새 런처가 필요한 경우 서명된 목록과 일치하는 실행 파일에만 표준 입력 파이프로 세션 권한을 넘긴다.

팀 EXE는 재배포 방지 장치가 아니다. EXE를 가진 사람이 파일이나 키를 추출할 수 있다. 유출되면 기존 팩의 접근 권한을 소급해 회수할 수 없다. 이후 배포는 새 키로 다시 암호화하고 새 팀 EXE를 별도로 배부한다.
