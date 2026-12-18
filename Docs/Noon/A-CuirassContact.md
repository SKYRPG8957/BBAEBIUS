# A · 흉갑 접촉과 함몰

`A-ImpactAngle`, `A-ContactRelief`에 이어 `CuirassContact.inl`을 연결한다. 충돌 캡슐의 접점을 실제 착용한 흉갑의 삼각형에 투영한다. 가죽과 판금, 겨드랑이처럼 흉갑이 빈 곳을 구분한다. 둔기와 찌르기는 기존 `ArmorResponse`로 갑옷 정점과 법선, 마모색을 갱신한다. 이전 흔적과 겹쳐도 원본에서 재계산하고 함몰 이동을 최대 1.8 mm로 제한한다. 판정, 체력, 절단, 방패와 출혈 시작점은 변경하지 않는다.

## 통합 담당자

1. `ArenaMode.cpp`에서 `Armory.inl` 다음에 `#include "CuirassContact.inl"`을 넣는다. `FArenaRuntime`의 `Sand::BleedTrace Trace;` 옆에 `FCuirassContact Cuirass;`를 선언한다.
2. `Runtime->Trace.reset(Game.boutId);` 다음에 `Runtime->Cuirass.Reset();`을 호출한다. 장비가 유지되어도 다음 경기 전에 변형을 복구한다.
3. `RecordContact`의 `Trace.record` 직후에 `Runtime->Cuirass.Strike(Game,Actor,After,Mark);`를 넣는다.
4. `DrawMarks`의 `Trace.visible` 람다 인자를 `const Sand::WoundMark& Raw`로 바꾸고 첫 줄에 `const auto Mark=Runtime->Cuirass.View(Game,Actor,Victim,Raw);`를 둔다. 피격자의 본 좌표를 덮어쓰지 않는다.

## 검수

`Tests/lead_cuirass_contact.cpp`는 실제 `Harness::cuirass`의 여섯 외형에서 가죽과 판금, 앞·뒤·양옆, 둔기·찌르기 96개 조합을 검사한다. 판금의 팔 구멍 24건은 표면을 만들지 않고 아래쪽 실체에만 투영한다. 손상 누적, 중복 무효화, 변형 반경과 장비 초기화를 포함한다. 기존 `noon_d04`도 함께 실행한다.

UE 검수는 실제 스윕이 동작하는 시나리오에서 `ARENA_MARK`를 확인하고 피격 전후와 재시작 프레임을 비교한다. 기존 CP04의 `-ArenaImpactCheck`는 이 접점 기록이 없어 표면 검증에 단독으로 쓸 수 없다. 갑옷 교체와 5대5, 무기 방향, 프레임 비용, 실기 가독성은 별도로 확인한다. 이 변경에서 실제 정점 변형 대상은 몸통 흉갑이다. 피부, 머리와 사지는 본을 따라가는 입체 흔적을 사용한다.
