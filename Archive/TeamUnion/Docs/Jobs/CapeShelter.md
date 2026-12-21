# M2 · 망토가 방패와 등을 통과하지 않는 보정

Performer.inl의 포즈와 장비·안장 변환을 얻은 다음 선수마다 `CapeShelter::step(dt, input)`을 호출한다. 입력은 월드 m, 두 어깨 left·right, 수평 등 방향 back, 어깨부터 아래로 7행×5열 순서의 authored 표본이다. torso·shield·saddle은 축 양 끝과 반경으로 만든 캡슐이다. 반경 0은 제외하고 saddle은 mounted일 때만 쓴다. wet은 0~1이다. 팔이 분리되거나 방패를 놓으면 해당 충돌체를 비운다.

첫 행은 두 어깨 사이에 고정한다. 나머지는 겹친 캡슐을 등 방향으로 벗어나게 하고 젖으면 아래로 처지며 이전 보정이 더 빨리 감쇠한다. damping은 초당 감쇠율이다. points는 결과 위치, delta는 원래 포즈에 더할 m 단위 보정이다. 둘 중 하나만 천에 적용한다. dt 0은 기존 결과를 유지하고 0.25초 초과 지연과 큰 위치 이동에는 이전 보정을 버린다. 등장·재시작에는 reset한다.

1.2 cm 여유를 포함한 최대 관통 깊이(m)를 initialDepth와 finalDepth로 비교한다. 고정점 충돌은 pinDepth로 별도 보고한다. 회전·교차 캡슐·방패 들기·기마·빗속 감쇠와 350 ms 지연을 포함한 240개 자세에서 고정점과 깊이를 검사했다. 천 표본 사이의 삼각형, 자기 충돌 및 프레임 사이의 연속 충돌은 통합 시 별도로 확인한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/cape_shelter.cpp -o Saved/cape_shelter`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
