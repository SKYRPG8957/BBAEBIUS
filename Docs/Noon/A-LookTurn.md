# A · B03 연결

전투 중 방향 선택을 먼저 처리한다. 일반 시점 회전만 좌우에 1.5배를 적용한다. 상하, 메뉴·거래, 휠 선택 감도와 저장 파일은 유지한다. 방어하는 쪽의 정면은 시선을 따른다.

기존 카메라 구도 비교는 같은 목표 각도를 유지하도록 합성 수평 입력만 조정했다. 배율 자체는 생략하지 않도록 실제 입력 전후 값을 기록한다. Development -ArenaViewTest 로그를 python -B Tests/noon_a_lookturn.py로 읽는다. 독립 noon_b03, noon_a03, noon_a_direction_input, player_view, noon_a_guard_follow 검증 통과.
