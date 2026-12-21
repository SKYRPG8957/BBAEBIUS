# J2 · 방패와 기마 전투의 시야 확보

FieldCamera.inl의 Frame이 기본 Eye와 Look을 만든 직후 `ShieldSight::step(frame, dt)`을 호출한다. 위치·반경·여유 거리는 월드 m, dt는 초, horizontalFov는 수평 시야각(rad), aspect는 가로/세로다. 선수·방패·말 머리·창은 Capsule로 근사하며 비활성 물체는 반경 0이다. target과 halfWidth·halfHeight는 상대의 보이는 몸통 중심과 반크기다.

좌우와 위쪽으로 이동할 수 있는 안전 영역을 충돌 검사해 leftRoom, rightRoom, liftRoom에 넣는다. 카메라 정면과 위 벡터를 기준으로 표적 타원 위의 점이 가려지는 비율을 센다. 12%를 넘으면 0.1 m 간격의 후보에서 기준을 만족하는 최소 이동을 찾고 동률은 선택한 어깨 방향 우선이다. 불가능하면 가장 덜 가리는 후보를 쓴다. obscured와 remaining은 보정 전과 적용 후 비율, requested는 목표 거리다. offset을 Eye와 Look 양쪽에 더하면 사용자의 회전이 유지된다.

수동 회전·주시 해제·뒤쪽 표적·화면 이탈은 부드럽게 복귀하며 1인칭은 즉시 보정을 해제한다. 컷에는 reset한다. 양쪽 어깨, 작은 창 스침, 말 머리, 벽 여유 축소, 가림 해제와 32대9를 검사했다. 투영 캡슐과 점 표본의 근사이므로 실제 메시, 대각선 벽 충돌과 화면 경계는 최종 카메라 스윕으로 확인한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/shield_sight.cpp -o Saved/shield_sight`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
