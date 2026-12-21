# M1 · 말의 재갈과 양손 사이 고삐

Stable.inl의 말과 Performer의 손 포즈를 확정한 뒤 `step(left, right, neck, headYaw, mounted, paused)`을 호출한다. 각 Line에는 손과 재갈 양 끝의 실제 월드 좌표와 길이(m), 잡고 있는지 여부를 넣는다. Neck은 목 밑과 머리 쪽 두 중심 및 반경(m)의 캡슐이다. Weather.inl의 Neck1~3과 Jaw 소켓을 참조한다. headYaw는 월드 수평 회전(rad)이다. 부위가 없거나 손을 놓았으면 held를 거짓으로 지정한다.

각 Rope에서 visible일 때만 손부터 재갈까지 21개 points로 리본을 만든다. 목을 돌아가는 활 모양 경로에 중력 방향 처짐을 보태며 정해진 길이를 이분 탐색한다. 짧은 줄은 고정점을 보존하고 shortfall에 부족한 m를 남긴다. tension은 0~1 연출값, pull은 오른쪽에서 왼쪽 장력을 뺀 값이다. 탑승 해제는 즉시 비우고 정지 중에는 직전 결과를 유지한다. 개체 변경은 reset한다.

좌우 고정과 한쪽 당김, 급회전, 길이 부족, 같은 고정점, 한 손 해제·하차·복귀를 검사했다. 단일 캡슐과 표본 기반 경로로 가죽 자체의 물리는 계산하지 않는다. 고정점이 목 안에 있거나 표본·중점의 관통이 남으면 obstructed가 참이다. 이때 소켓과 반경을 확인하고 노출을 제한한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/rein_tension.cpp -o Saved/rein_tension`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
