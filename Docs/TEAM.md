# GPT와 함께 하는 네 명의 노트북 개발

## 바로 시작하기

각자 자기 계정으로 **로컬 프로젝트에 접근할 수 있는 Codex 채팅**을 연다. 한 노트북에서 두 채팅을 열면 빈 폴더도 둘을 준비한다. 두 세션을 꼭 열 필요는 없다. 아래 지시를 참여할 채팅마다 한 번 보낸다.

> https://github.com/SKYRPG8957/BBAEBIUS 의 main을 이 채팅 전용 새 폴더에 복제해. AGENTS.md와 Docs/TEAM.md를 읽고 공유 작업표에 빈 일 하나를 예약해. 배정이 확인되면 전용 브랜치에서 바로 구현하고 테스트해. 담당한 코드, 테스트, 인수인계 세 파일만 검토한 뒤 그 브랜치에 푸시하고 검토 대기로 바꿔. main 병합과 비공개 자료 업로드는 하지 마.

주소를 열기만 하면 프로그램이 실행되는 방식은 아니다. 쓰기 권한을 받은 GPT가 지시를 읽고 자신의 작업 세션에서 실행한다. 작업표 갱신과 기능 브랜치 전송은 위 지시처럼 사용자가 허용한 범위에서만 진행한다. 일반 채팅에서 도구가 없다면 로컬 Codex 또는 GitHub 쓰기 권한이 연결된 코딩 환경을 사용한다.

## 각 노트북에서 한 번 준비할 것

- 원격 제어 창에서 연 프로그램은 원격 PC에서 실행된다. 노트북 자체를 쓰려면 원격 창을 최소화하고 **노트북에서 직접** [Windows 앱](https://learn.chatgpt.com/docs/windows/windows-app), [Git for Windows](https://git-scm.com/downloads/win), [Python](https://www.python.org/downloads/windows/) 3.11 이상을 설치한다. Git LFS 옵션도 켠다. 로그인 정보나 비밀 키는 채팅이나 저장소에 복사하지 않는다.
- 소유자가 [저장소 접근 설정](https://github.com/SKYRPG8957/BBAEBIUS/settings/access)에서 나머지 세 명의 GitHub 계정에 쓰기 권한을 부여한다. 이미 권한이 있다면 그대로 사용한다. 각자 초대를 수락하고 자기 계정으로 연결한다. ChatGPT 비즈니스 멤버십과 GitHub 쓰기 권한은 별개다.
- 두 채팅은 예를 들어 `D:\Arena\one`과 `D:\Arena\two`를 각각 로컬 프로젝트로 연다. 원격 데스크톱의 진행 중인 폴더, OneDrive 동기화 폴더, 같은 복제본의 두 창은 공유하지 않는다. 각 세션에서 `git rev-parse --show-toplevel`을 확인한다.
- C++17 테스트는 컴파일러가 필요하다. Windows는 Visual Studio의 C++ 데스크톱 개발 도구, UE 편집은 UE 5.9와 게임 개발용 C++ 구성 요소까지 설치한다. 모델링과 모션 작업을 포함해 [공개 편집 자료](STUDIO.md)를 각 노트북에 설치할 수 있다. 에셋 없이도 소스와 독립 검사를 진행할 수 있다. 패키징은 자료가 준비된 PC로 모아도 된다.
- [OpenAI 계정 안내](https://help.openai.com/en/articles/10471989-openai-account-sharing-policy)에 따라 각자 자기 계정을 사용한다. A1부터 D2까지는 이 프로젝트의 작업 번호다. 유료 시트 구매를 요청하거나 계정을 공유하지 않는다.

## GPT가 하는 순서

1. 전용 복제본에서 `git status --short --branch`로 현재 작업을 확인한다. 이미 배정받은 폴더는 `python Scripts/Claim.py start`로 원래 일에 복귀한다. 기존 변경을 삭제하거나 강제 체크아웃하지 않는다.
2. 새 작업은 동일한 최신 `main`에서 시작한다. 사용자에게 GitHub 작업표 갱신을 허용받은 세션만 `python Scripts/Claim.py start`를 한 번 실행한다. Windows에서 `python`을 쓸 수 없고 실행기가 있다면 `py -3`을 쓴다. 상태 조회는 `python Scripts/Claim.py status`다. 시작 명령은 **하나의** 빈 작업만 요청한다.
3. 배정 결과에서 목표, 검사 조건, 세 파일을 확인하고 즉시 구현한다. [실제 작업 목록](Jobs.json)의 순서가 기본 우선순위다. 초기 라운드는 공통 파일 충돌을 막기 위해 C++17 기능 모듈 하나와 독립 테스트, 어디에 연결할지 설명하는 짧은 문서로 나누었다. 편집 경로는 시작 명령 출력 그대로다. [평상시 파일 담당표](Seats.json)는 통합 후의 담당 가이드다. 첫 작업에서 기존 공통 파일을 덮어쓰지 않는다.
4. 독립 테스트를 직접 컴파일하고 실행한다. 예를 들어 첫 작업은 저장소 루트에서 `c++ -std=c++17 -Wall -Wextra -Werror Tests/read_opponent.cpp -o Saved/read_opponent`로 컴파일하고 실행한다. `Saved`가 없으면 먼저 만든다. MSVC 개발자 터미널에서는 `cl /std:c++17 /EHsc /utf-8 /W4 Tests\read_opponent.cpp /Fo:Saved\ /Fe:Saved\read_opponent.exe`를 쓸 수 있다. 다른 작업은 파일명을 바꾼다. UE를 실행하지 않았다면 그 점을 명시한다.
5. 인수인계에 API, 단위, 호출 순서, 기존 코드에 넣을 위치, 검증 결과와 한계를 적는다. `git add --` 뒤에 자기 세 경로만 넣고 `git diff --cached --check`와 실제 diff를 검토한다. 개인 자료와 원본 데이터가 없는지 확인한다. 기능 전송이 허용된 경우 해당 브랜치에만 커밋하고 `git push -u origin HEAD` 후 `python Scripts/Claim.py review`를 실행한다. git 사용자 정보는 본인의 GitHub 비공개 이메일 설정을 따른다. 전송하지 않았다면 작업을 로컬에 보존하고 알려 준다.
6. 사용하지 않은 자리를 돌려줄 때는 소유한 폴더에서 `python Scripts/Claim.py release`를 사용한다. 수정이나 커밋이 남은 작업은 반환할 수 없다. 완료된 일을 자동으로 재배정하지 않는다.

## 예약 방식과 실패 시 처리

**실시간 작업표는 [team/queue의 Assignments.json](https://github.com/SKYRPG8957/BBAEBIUS/blob/team/queue/Docs/Assignments.json) 한 곳**이다. main 파일은 초기 형식이다. 게임에 병합하지 않는다. 예약에는 공개 임의 ID, 작업 상태, 기준 커밋과 브랜치명만 저장한다. 개인 경로와 계정 토큰은 기록하지 않는다. 예약 ID는 소유권 검증용 비밀번호가 아니다. 쓰기 권한이 있는 팀원을 신뢰하는 구조다.

`Claim.py`는 읽어 온 커밋을 부모로 작업표만 새로 커밋하고 일반 fast-forward push를 시도한다. 누군가 먼저 등록하면 새 상태를 읽고 다음 빈 일을 선택한다. 확인 전에는 코드를 수정하지 않는다. 같은 작업 폴더에서 다시 시작하면 같은 ID로 복구한다. 여덟 일이 모두 찼다면 작업을 빼앗지 않는다. 새 푸시 권한이 없는 경우 공유 작업으로 등록했다고 보고하지 않는다.

### Git 자격 증명은 없고 GitHub 연결 도구가 있는 GPT

1. GitHub 도구로 `SKYRPG8957/BBAEBIUS`의 쓰기 권한과 main의 최신 커밋을 읽는다. `Docs/Jobs.json`은 main에서, `Docs/Assignments.json`은 **team/queue**에서 읽는다. 라운드가 같은지 확인한다. 예약 요청이 재시도라면 기존 ID부터 찾는다.
2. 로컬에서 `python -c "import secrets; print(secrets.token_hex(12))"`로 24자리 소문자 ID를 한 번 만든다. 이전 요청 결과를 잃지 않도록 ID를 해당 세션에 유지한다. jobs 순서로 첫 빈 키를 찾아 다른 항목을 모두 보존하며 claims에 하나만 추가한다. 값은 `{"ticket":"24자리ID","state":"active","branch":"work/b1/arena-01-ID앞10자리","base":"main의 전체 커밋 SHA"}` 형식으로, b1은 배정된 번호의 소문자다.
3. GitHub 파일 수정 도구의 브랜치를 `team/queue`로 명시하고 읽을 때 받은 **파일 SHA**를 전달한다. 충돌하면 최신 표를 다시 읽고 자기 ID가 있는지 확인한 후 빈 작업을 다시 고른다. 요청 결과가 불확실할 때는 새로운 ID를 만들지 않는다. 재조회해서 내 ID와 브랜치가 일치하는 경우에만 진행한다.
4. Git 복제본에서는 `python Scripts/Claim.py bind --ticket 24자리ID`를 실행해 브랜치에 연결한다. GitHub 도구만 있으면 기준 커밋에서 확인된 작업 브랜치를 만든 뒤 담당 파일만 그곳에 작성한다. 같은 SHA 검사로 내 행만 review로 갱신하고 revision에 실제 반영된 커밋 SHA를 적는다. 실행 환경이 없어 검증하지 못했다면 그 상태를 기록한다.

## 통합과 오프라인 개발

- 통합 담당 GPT는 별도 요청을 받으면 표에서 review 상태인 브랜치를 확인한다. 실제 커밋이 revision과 같은지, 변경 경로가 세 파일인지, 시뮬레이션과 언리얼 회귀가 없는지 검증한다. 메인에 연결할 때 통합 브랜치에서 호출부를 작성한다. 별도 허가가 있어야 main으로 병합한다. 통합한 일은 표에서 done으로 남긴다.
- 오프라인이 예상되면 먼저 온라인에서 배정받고 출발한다. 같은 노트북의 경로 충돌은 `python Scripts/Team.py check D:\Arena\one D:\Arena\two`로 검사한다. 인수인계는 깨끗한 작업 폴더에서 `python Scripts/Team.py handoff D:\Transfer\job.bundle`을 실행한다. 수신자는 배정된 별도 복제본에서 `python Scripts/Team.py inspect D:\Transfer\job.bundle`로 비교한다. 자동 병합은 없다. [Git bundle 공식 문서](https://git-scm.com/docs/git-bundle)
- 완전히 오프라인에서 수동 분담으로 시작해야 할 때만 검증한 같은 버전의 팀 시작 묶음에서 `Start.cmd`를 실행한다. 서로 다른 A, B, C, D를 합의해 고른다. 수동 폴더는 온라인 작업표에 자동 등록되지 않는다. 한 라운드에서 수동과 온라인 배정을 섞지 않는다.
- 언리얼용 개발 자료를 각자 받을 권한이 있으면 팀 전용 개발 ZIP을 세션 바깥에 풀고 `python Scripts/Team.py assets D:\Kit\BBAEBIUS`를 실행한다. 각자 독립 사본과 SHA-256을 확인한다. 생성물과 원본은 공개 저장소에 넣지 않는다. 맵과 블루프린트는 [에디터의 체크아웃과 잠금](https://dev.epicgames.com/documentation/unreal-engine/using-source-control-in-the-unreal-editor?lang=en-US)을 지원하는 공급자에서 잠근다. 오프라인에서는 미리 한 사람에게 맡긴다.
