# A · 실기 피격 표면 검수

`-ArenaSurfaceCheck`는 `A-CuirassContact`까지 연결된 네이티브 개발 빌드에서 단독 실행한다. `-ArenaImpactCheck`는 기존 전투 회귀용으로 유지한다. 이 검사는 렌더링이 필요하다.

## ArenaMode.cpp 연결

- `FractureCheck.inl` 다음에 `#include "SurfaceCheck.inl"`을 넣고 `Verify` 조건에 `SurfaceCheck`를 더한다. Shipping 상수 목록에도 `SurfaceCheck=false`를 포함한다.
- `Verify`의 입력 선택을 `Keys=SurfaceCheck?SurfaceKeys():FractureCheck?FractureKeys():...`로 시작한다. `FractureMouse` 호출 옆에 `if(SurfaceCheck){MouseX=SurfaceRun.mouseX();MouseY=0;}`을 추가한다.
- `LiveBlade`와 `LiveImpact`에서 `!Verify||FractureCheck`와 동등한 조건에 `SurfaceCheck`를 추가한다. `PoseDt`는 `(Runtime->DirectionTest||Runtime->SurfaceCheck)?1.f/60:Dt`로 결정한다.
- 개발 카메라에서 `if(Runtime->SurfaceCheck){ViewCamera->GateOffset=FVector2D::ZeroVector;Runtime->SurfaceView(Rival,SurfaceMarks,Eye,Aim,Lens,Post);}`를 호출한다. 개발 HUD 생략 조건에 `R.SurfaceCheck`도 넣는다.

## 판정과 한계

게임 내 철퇴와 호플로마쿠스의 창을 검수용으로 민우에게 장착한다. 고정 상대에게 실제 약공격 또는 강공격을 한 번씩 입력한다. 철퇴는 휠을 누른 상태로 좌우에서 스윙한다. 창은 정면 찌르기다. 두 경우에 각각 최대 열 가지 초기 거리와 방향을 탐색한다. 다른 곳을 맞히면 기록 후 새 경기에서 다시 시도한다. 명중 부위, 손상량, 피격 시각, 이동한 정점 수는 미리 지정하지 않는다.

`ARENA_SURFACE_HIT`에서 몸통의 실제 스윕이 확인되고 타박 또는 찌르기가 하나만 보이며 실제 흉갑의 정점이 0.001 mm를 넘어 1.801 mm 이내로 움직여야 한다. 같은 경기에 중복 기록이 생기거나 다음 경기에 함몰이 남으면 실패다. `ARENA_SURFACE_END`는 두 가지 피격, 두 번의 초기화, PNG 파일 수와 실패 수를 보고한다. 실패 시 종료 코드는 6이다.

`Saved/SurfaceCheck/<실행 ID>`의 각 성공 시도에서 공격 직전, 명중 후 두 프레임, 열아홉 프레임 뒤를 차례로 본다. 밝은 무늬와 갑옷의 경계, 표면이 공중에 뜨는지, 관통이나 카메라 가림이 있는지는 사람이 판정한다. 파일 생성과 정점 검사만으로 최종 그래픽을 승인하지 않는다.

`Tests/lead_surface_check.cpp`가 20개 입력과 판정 조건을 C++17로 통과했다. 독립 검사에서 합성한 기록은 판정 로직에만 쓰인다. UE 실제 스윕과 캡처는 실행 담당자가 별도로 확인한다.

실기 코드에서 음성 채널 Track과 흉갑 PlateState의 이름을 분리했다. 정점 이동 거리의 음수 입력도 통과시키지 않는다.

첫 실기에서 철퇴의 기본 올려치기는 다리, 내려치기는 머리나 팔에 먼저 닿았다. 창은 2.24 m에서 몸통의 774개 정점을 최대 0.4659 mm 움직였다. 방패가 공격 전 화면을 가려 카메라를 무기 쪽으로 옮겼다. 재검사에서는 `ARENA_SURFACE_POINT`의 실제 투영 위치와 법선도 비교한다.
