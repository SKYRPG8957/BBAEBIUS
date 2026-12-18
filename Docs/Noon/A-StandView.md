# A · #50 던진 돌의 UE 렌더 연결

기존 `RollingStones.inl` 뒤에 `#include "CrowdStoneView.inl"`을 넣는다. `FArenaRuntime`에 `FCrowdStoneView CrowdStones;`를 두고 `Spectators.step` 직후 매 프레임 `Runtime->CrowdStones.Update(Runtime->Spectators,Runtime->Gravel);`를 호출한다. 활성 개수가 0일 때에도 한 번 더 호출해야 이전 장면의 돌이 숨겨진다.

기존 `Gravel.Batch[0/1]`에서 팀의 SM_Fieldstone1·2와 재질을 그대로 사용한다. 원본 인스턴스 배열은 유지하고 별도 컴포넌트를 필요할 때만 만든다. 기존 FShape의 실측 바운드와 바닥 지지 보정을 그대로 적용한다. 날아올 때와 구를 때만 변환을 변경하며 물리·오버랩·내비게이션을 모두 끈다. `FCrowdStoneView::Rendered`가 현재 표시 슬롯 수다.

`Tests/noon_a_stand_view.cpp`는 가짜 UE 컴포넌트로 기존 모델·재질의 재사용, 재생성 제한, 움직임과 정지, 장면 해제, 누락된 에셋 처리를 확인한다. 실제 UE 빌드와 화면 검수는 총괄이 진행한다. 화면에서 선수를 관중석과 가까운 반경 114m, 각도 0.72rad 부근에 두고 유효타 없이 14초 이상 지켜본다. 던진 돌의 이동이 관중석에서 시작하는지, 담 통과·그림자·첫 착지음·회전·지면 정지까지 끊기지 않는지 확인한다. 중앙에서는 돌을 생성하지 않는다. 임시 구체로 대체하지 않는다.
