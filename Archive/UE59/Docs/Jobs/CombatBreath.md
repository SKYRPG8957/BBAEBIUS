# L1 · 선수의 호흡과 어깨 움직임

Performer.inl에서 선수별로 `CombatBreath`를 보관하고 전투 틱 뒤 `step(fighter, dt, exchange, impact)`를 호출한다. dt는 초(한 번에 최대 60초), exchange는 확정된 최근 교전 강도 0~1, impact는 새 피격이 발생한 한 틱만 참이다. flash 증가도 감지한다. 정지 시 dt 0, 재시합·인물 교체 시 reset한다. 게임의 체력·호흡 자원·판정에는 쓰지 않는다.

Pose의 phase는 0~1 주기, frequency는 초당 주기 수, expansion과 leftLift·rightLift는 흉곽 확장과 양쪽 쇄골 추가 높이(m)다. held는 잠시 멈춘 상태, interrupted는 새 피격, exhales는 해당 틱의 날숨 개수다. CastMotion.cpp의 흉곽과 쇄골에 cm로 변환해 더하고 기존 조준과 손 IK를 적용할 때 머리·무기 목표를 유지한다. 원래 Labor와 중복하지 않는다. 분리된 팔에는 높이를 적용하지 않고 행동 불능이면 초기화한다.

질주·대기·교전·회복 60초의 30/60/120 Hz 누계와 위상, 피격·동작 시작·피로·폐 손상 뒤 게임의 행동 중단, 재시합과 긴 프레임을 검사했다. 수치는 허구의 게임 모션용이다. 리그별 가슴 변형과 조준 안정성은 통합 후 확인한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/combat_breath.cpp -o Saved/combat_breath`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
