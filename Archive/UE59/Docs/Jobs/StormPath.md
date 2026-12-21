# H2 · 경기장을 가로지르는 소나기

시합마다 `StormPath(seed, direction)`을 만든다. direction은 처음 강수대가 이동할 수평 방향이다. 재시작은 `reset(seed, direction)`이다. Duel의 Climate 갱신 후 `advance(seconds, wind)`를 프레임마다 한 번 호출한다. 월드 풍속 단위는 m/s다. 풍향이 바뀌어도 누적 위치를 회전시키지 않으며 바람이 없으면 그 자리에 머문다. 긴 이동은 640 m 주기로 접어 좌표가 커지지 않게 한다.

Squall.inl에서 카메라와 각 입자 구역의 월드 위치(m)를 `sample(position, climate, roof)`에 전달한다. 반환 rain·sleet·snow·clear 합계는 1이다. 전역 강수 채널의 상대량으로 진눈깨비 비율을 보간한다. cover는 이미 반영된 차폐율이다. Eaves에는 처마 안쪽 반경 두 개, 폭, 지면 기준 높이와 경계 완화 거리(m)를 지정한다. 폭 0은 차폐 해제다. 처마는 타원형 띠이며 폭은 단축 기준 근사다. 게임 전역의 하늘·노면 마찰·낙뢰·난수는 수정하지 않는다.

세 방향에서 10 m/s로 240 m를 이동할 때의 24초 시차, 계절 전환, 무풍·시드·장기 이동과 처마 경계 연속성을 검사했다. 강수대 크기와 반복 간격은 연출값이다. 실제 처마 메시와 국소 입자 분포는 통합 시 확인한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/storm_path.cpp -o Saved/storm_path`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
