# 팀 Git 사용법

> **공개 저장소입니다.** Git LFS 파일과 커밋 기록도 공개됩니다. 직접 제작했거나 원본 공개 재배포가 허용된 자료만 올리세요. Fab 구매품, 엔진 파일, 타인의 음원, 서명 키와 토큰을 커밋하지 마세요. 커밋 이메일은 GitHub 계정의 Settings → Emails에서 제공하는 비공개 주소를 쓸 수 있습니다.

공동 작업은 [GPT 작업 배정 안내](TEAM.md)를 먼저 읽습니다. 이 문서의 일반 브랜치 절차는 수동 작업 시 참고합니다.

## 처음 한 번

1. 저장소 소유자가 [협업자 설정](https://github.com/SKYRPG8957/BBAEBIUS/settings/access)에서 Add people로 나머지 세 명을 추가합니다. 각자 초대를 수락해야 푸시할 수 있습니다.
2. 각 PC에 [Git for Windows](https://git-scm.com/download/win)를 Git LFS 옵션과 함께 설치합니다. Git Bash에서 다음 명령을 실행합니다. 이미 복제했다면 저장소 안에서 마지막 줄만 실행하세요.

   ```bash
   git lfs install
   git clone https://github.com/SKYRPG8957/BBAEBIUS.git
   cd BBAEBIUS
   bash Scripts/setup.sh
   ```

   스크립트는 이 저장소의 LFS 훅을 설치하고 자동 병합이 필요한 pull을 차단합니다. 이어서 현재 버전의 LFS 파일을 받아 무결성을 검사합니다. 실패 시 에디터를 열기 전에 오류를 해결하세요. ZIP 다운로드는 피하세요.

## 매일 작업할 때

에디터를 닫고 Git Bash에서 시작합니다. 아래 작업 이름과 경로는 예시입니다.

```bash
git status --short
# 변경 사항이 없을 때 진행
git switch main
git pull --ff-only
git switch -c feature/player-jump
```

- 작업할 맵이나 블루프린트를 팀 채팅에 먼저 적으세요. 같은 파일은 한 사람씩 편집합니다. 기존 에셋은 가능하면 `git lfs lock "Content/BBAEBIUS/Maps/Main.umap"`으로 잠그고 `git lfs locks`로 확인합니다. 자동 잠금은 없습니다. 잠금에 실패하면 편집 전에 담당자와 조율하세요.
- Content/BBAEBIUS 아래 Maps, Blueprints, Art, Audio, UI로 나눕니다. 개인 실험은 Content/Developers 아래에 두고 공유 에셋에서 참조하지 마세요.
- 파일 이동과 이름 변경은 콘텐츠 브라우저에서 진행합니다. 저장하고 Play로 확인한 다음 에디터를 닫습니다.

```bash
git status --short
git add -- Content/BBAEBIUS/Blueprints/BP_Player.uasset
git diff --cached --stat
git lfs status
git commit -m "플레이어 점프 추가"
git push -u origin HEAD
```

GitHub의 Compare & pull request에서 main으로 PR을 열고 동료 한 명이 확인한 뒤 합치는 것을 권장합니다. 합친 뒤 잠근 사람이 `git lfs unlock "Content/BBAEBIUS/Maps/Main.umap"`으로 해제합니다. 바이너리 충돌이 나면 두 브랜치를 보존하고 담당자와 기준 버전을 정해 에디터에서 변경을 다시 적용하세요. 강제 푸시는 피하세요.

## 관리 비용과 문제 해결

- LFS는 변경 버전마다 파일 전체가 저장됩니다. 대용량 원본을 자주 올리기 전 소유자 계정의 Billing and licensing에서 사용량과 예산을 확인하세요.
- 에셋이 보이지 않으면 에디터를 닫고 `bash Scripts/setup.sh`를 다시 실행합니다. `git lfs ls-files`로 관리 파일을 볼 수 있습니다.
- GitHub에서 권한 오류가 나면 초대 수락 여부와 Git Credential Manager에 로그인한 계정을 확인합니다.

## Codex에서 커밋이 보이지 않을 때

1. [GitHub의 main 기록](https://github.com/SKYRPG8957/BBAEBIUS/commits/main/)이 보이는지 확인한다. 저장소 소유자는 SKYRPG8957이다. GitHub 접근 권한과 각자 연결한 ChatGPT의 GitHub 접근 범위를 확인한다.
2. 저장소가 비어 있을 때 시작한 작업은 그대로 보존한다. Codex에서 최신 main을 기준으로 새 작업을 연다. 기존 환경의 스냅샷이 비어 있으면 저장소를 새로 연결한 환경에서 작업한다.
3. 기존 작업을 진단할 때는 아래 읽기 명령을 먼저 사용한다.

```bash
git status -sb
git rev-parse --show-object-format
git ls-remote --symref origin HEAD refs/heads/main
```

현재 원격은 SHA-256을 사용한다. 로컬이 sha1이고 원격 해시가 64자리이면 기존 폴더에서 강제로 pull하거나 초기화하지 않는다. 최신 Git으로 새 폴더에 정상 복제한 후 필요한 작업 파일만 옮긴다. 원격 형식이 동일하고 로컬 변경이 없다면 `git fetch origin`과 `git log --oneline -5 origin/main`으로 원격 기록을 확인한다.
