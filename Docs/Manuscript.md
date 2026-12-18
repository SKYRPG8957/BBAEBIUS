# #15 · 서약 영상과 필사본 UI 인계

기준은 #21의 `1dc07dbd9ded`다. 기존 서약 영상과 플레이어를 사용한다. 이 브랜치는 메뉴, 결투 HUD, 조작법, 일시정지, 승패와 장비 선택 화면을 담당한다. 공통 입장 순서와 카메라, 새 계약 장면은 통합 담당 범위다.

## 합본에 반영할 때

1. #21이 들어간 상태에서 이 브랜치와 `1dc07dbd9ded`의 차이만 비교한다. 이미 시점과 입장 코드를 합쳤다면 `ArenaMode.cpp`를 통째로 덮어쓰지 않는다. 기존의 입력, 서문, 음향, 카메라, 공통 게임 흐름을 유지한다.
2. `Content/Manuscript` 세 파일과 `Config/DefaultGame.ini`의 UFS 스테이징 항목을 함께 넣는다. `git lfs pull --include="Content/Manuscript/Pigments.png"` 실행 후 PNG 크기는 9,535,211바이트다. `Chronicle.ttf`는 Noto Serif KR에서 한글과 필요한 기호를 추린 고정 굵기 글꼴이다. 동봉한 SIL OFL을 유지한다.
3. `Prologue.h`의 새 버튼 좌표, `FolioControls.h`, `Pigments.inl`, `Manuscript.inl`을 함께 사용한다. `ArenaMode.h`의 두 UPROPERTY, `BeginPlay`의 텍스처와 글꼴 초기화, `BookFace`를 반영한다. UE 5.9에서 `FCanvasTextItem`은 Slate 글꼴을 지정해도 UFont를 검사한다. `BookCanvasFont`와 `Item.Font`를 빼면 한글이 사라진다.
4. `Menu()`, `Hover`, `Play`의 클릭 처리, `BlockedButtons`, 커서 전환을 가져온다. `TickPrologue`와 클릭 영역을 함께 확인한다. `DrawHUD`는 파일 끝에서 `#include "Manuscript.inl"`로 한 번만 연결한다.
5. #18·#19의 `G.playerView`, `G.entry`, `R.Director`를 사용하는 합본에서는 다음 패치로 필사본의 키 안내와 입장 표시만 갱신한다. #21 단독 빌드에서는 적용하지 않는다.

```sh
git apply --check Docs/Manuscript-Entry.patch
git apply Docs/Manuscript-Entry.patch
```

#19의 직접 입장을 사용하는 경우 시네마틱 종료와 건너뛰기가 같은 진입 경로를 사용하도록 한다. 기존 자동 카메라의 `Entrance=2.35f`를 중복 실행하지 않는다. 서문 진입 시 `Entrance=0`과 `Director.Fresh=true`를 유지한다. 합본에서 키가 바뀌면 패치의 조작법도 함께 맞춘다.

## 검증 범위

- 이 브랜치에서 MSVC C++17로 `Tests/prologue.cpp`, `duel.cpp`, `field.cpp`, `campaign.cpp`, `stress.cpp` 통과. 24~144Hz 재생 상태와 화면 비율별 클릭, 재시작, 실패 복구를 포함한다.
- #21 기반 UE 5.9 Windows 개발판에서 오디오를 켜고 82초 재생 종료를 확인했다. 무음 자동화 모드 `-NoSound`에서 영상 진행 정지와 우회 진입이 한 번 관찰됐다. 영상 검증에는 오디오 출력을 켠다.
- 별도 로컬 비교본에서 수정한 한글 조작법과 서문 안내, 전투 게이지 표시를 확인했다. 입력, 서문 통과, 시점 전환 자동 검사도 종료까지 확인했다. 공식 합본 검증은 팀장 공지 후 새 폴더에서 진행한다.
