# P1 · 카메라 흔들림과 시각 피로 저감

FieldCamera.inl에서 기본 카메라 위치와 조준을 얻은 뒤 `MotionComfort::step(dt, input)`을 한 번 호출한다. yaw와 pitch는 사용자가 정한 라디안 값을 그대로 통과시킨다. phase는 보폭 위상(rad), sprint와 mounted는 0~1 강도, sideways는 좌우 -1~1, hit와 thunder는 연출 펄스 0~1이다. reduction은 0~1 저감 비율이다.

localShift(m)를 카메라 앞·오른쪽·위 축에서 월드로 바꾸어 Eye와 Look에 똑같이 더한다. roll과 fovDelta는 도 단위로 기본 기울임과 시야각에 더한다. 원래의 Bob·Step·Bank와 강타 시야각 변화를 해당 성분에 중복 적용하지 않는다. 이동은 8.5 cm와 초당 68 cm, 회전은 2.1도와 초당 13도, 렌즈 변화는 8도와 초당 19도를 상한으로 한다.

정지 중 dt는 0초, 복귀 직후 한 틱에는 최대 0.1초만 반영한다. 컷에는 reset을 쓰고, enabled를 끄거나 저감을 1로 설정하면 속도 제한과 무관하게 즉시 효과를 제거한다. 30/60/120 Hz 연속 타격과 낙뢰, 단계별 누적 이동량, 최대 변화량, 정지·복귀·감쇠 종료와 Game 회전 보존을 검사했다. 수치는 연출 기본값이며 실제 체감과 화면비별 시야는 통합 후 확인한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/motion_comfort.cpp -o Saved/motion_comfort`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
