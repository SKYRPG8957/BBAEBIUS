# 배비우스 Windows 런처

[**BBAEBIUS-Launcher.exe 다운로드**](https://github.com/SKYRPG8957/BBAEBIUS/releases/latest/download/BBAEBIUS-Launcher.exe)

처음 설치할 때도, 업데이트할 때도 위 파일 하나를 실행하세요. GitHub 로그인이나 Unreal Engine 설치는 필요 없습니다. Windows 10/11 x64, .NET Framework 4.8, 처음 설치할 때 여유 공간 4GB 이상을 권장합니다.

1. 런처를 열면 공개 배포본을 확인하고 본편을 설치합니다. 이전 런처가 이미 열려 있으면 **F5**를 누르거나 창을 닫고 다시 엽니다.
2. **게임 시작**을 누르면 버전을 다시 확인합니다. 새 버전이 있으면 설치한 뒤 같은 게임에서 스토리, 무한 도전, 고전 결투, 훈련장과 사설 대전을 즐길 수 있습니다.
3. **업데이트 확인**은 게임을 실행하지 않고 새 버전을 설치합니다. 일시 정지하면 중단한 다운로드를 이어받을 수 있습니다. 연결할 수 없을 때는 설치된 버전을 확인하고 오프라인으로 실행할 수 있습니다.
4. 오른쪽 위 설정에서 실행 옵션과 설치 위치를 확인합니다. 파일 복구와 직전 설치본 실행도 여기서 선택합니다.

기본 설치 위치는 `%LOCALAPPDATA%\BBAEBIUS\Game`입니다. 업데이트는 임시 폴더에서 검증한 뒤 활성 버전을 바꿉니다. 게임이 실행 중이면 종료 후 다시 시도하세요. 이전 버전이 필요하면 설치 폴더를 직접 지우지 마세요.

## Windows 배포 점검

- `./Tools/Launcher/Build.ps1`은 일반 런처 한 종류만 만듭니다. `-Check`로 별도의 로컬 검증 프로그램을 빌드합니다. 로컬 빌드는 Windows 배포자 계정에서 새로운 공개 패키지용 키를 최초 한 번 생성합니다. 공개 파일을 읽는 데 필요한 값은 모든 배포용 EXE에 포함됩니다. 공개 게임은 누구나 설치할 수 있습니다. 비공개 자료 보호 용도로 이 방식을 사용하지 마세요.
- 게시자는 검토한 게임 실행용 ZIP만 `Publisher/Protect.ps1`로 포장합니다. 공개할 파일은 `BBAEBIUS-Launcher.exe`, `BBAEBIUS-Win64.bbpack`, `BBAEBIUS-Win64.feed` 세 개입니다. 태그는 `game-v<게임 버전>`입니다. 소스 에셋, ZIP 원본, 개인 키, 로컬 서명 자료와 테스트 프로그램은 올리지 않습니다.
- `Publisher/index.py`로 ZIP, 런처 해시와 실제 두 자산 ID를 기록한 뒤 `Publisher/Sign.ps1`로 서명합니다. 앱 파일을 바꾸면 런처 빌드 번호를 올립니다. 런처는 시작 전에 서명과 해시를 검사하며 이전 배포 번호로 자동 전환하지 않습니다. 이전 설치 기록은 읽기만 지원합니다.
- 초안이 남아 있으면 이전 공개판도 정상 서명 검사에 통과합니다. 게시 후에는 아래 명령으로 **일반 런처가 읽는 최신 공개본**과 이번에 서명한 배포 정보를 대조합니다. 버전, 배포 번호, 패키지 또는 파일 목록이 다르면 실패합니다. 이 검사는 설치본과 저장 파일을 바꾸지 않습니다.

```powershell
./Tools/Launcher/Build.ps1 -Check
& ./Saved/Perf/PublicCheck63/BBAEBIUS-Launcher.exe online expect ./Saved/Delivery/Release-1.1.4/BBAEBIUS-Win64.feed
if ($LASTEXITCODE) { throw 'GitHub 공개 버전과 배포 대상이 다르거나 다운로드 확인에 실패했습니다.' }
```

- 검증 프로그램은 `public`으로 리소스 분리를 검사합니다. `<feed> <bbpack> <빈 경로> verify`로 모든 블록을 검증하고 `online pack <빈 경로> probe`로 공개 다운로드의 앞뒤를 확인합니다. 마지막 인자를 `play`로 바꾸면 새 설치와 실제 게임 타이틀 실행을 검사합니다.
