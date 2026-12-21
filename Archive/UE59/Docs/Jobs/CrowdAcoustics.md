# G2 · 층별 관중석 함성과 반사음

Gallery.inl에서 구역별 고정 번호를 정하고 ArenaMode.cpp에서 카메라 포즈가 정해진 뒤 `evaluate(zones, count, listener, dt, limit, rate, outerWall)`로 최대 110개 구역을 계산한다. base(월드 m)에 seatHeight(m)를 더해 음원 위치를 구한다. level과 아치 차폐율 blocked는 0~1, priority는 클수록 먼저 배정한다. 사용하지 않는 번호는 level 0으로 둔다. listener는 귀 위치와 정면·위 벡터, dt는 초, rate는 Hz, outerWall은 외벽 반경(m)이다. 시합과 카메라 컷에서 `reset()`한다.

반환 Mix에서 count 미만만 순서대로 읽는다. direct와 reflection은 seconds초 지연 후 채널별 left와 right를 곱한다. 각 경로에 `y += alpha * (x - y)` 저역 통과 필터를 독립 적용한다. 343 m/s와 구역 뒤 외벽의 접평면 거울 음원을 사용하며, 반사와 양 채널 이득의 전체 절댓값 합은 0.90으로 제한한다. 출력 순서는 우선순위, 이득, 구역 번호 순이다. 카메라 급회전은 팬을 시간에 따라 완화한다.

좌우 대칭, 거리·층별 지연, 차폐, 180도 회전, 중앙과 벽 근처의 110구역 합계와 단일 채널 선정을 확인했다. 반사계수와 차폐는 연출용이다. 기존 ArenaAudio는 24 kHz 모노이므로 실제 방향감은 통합 시 스테레오 버스와 경로별 지연 버퍼를 준비한 뒤 청취해야 한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/crowd_acoustics.cpp -o Saved/crowd_acoustics`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
