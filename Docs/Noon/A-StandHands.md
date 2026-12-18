# A · #50 앞줄 관중의 꽃다발

`Terraces.h`의 `bouquetPose`와 함께 적용한다. 의상과 신장, 좌석 풀을 그대로 유지한다. 돌을 던질 때는 지정된 한 사람만 기존 제어를 받고, 승리 뒤에는 근처 두 사람에게 오른손과 왼손 보조 동작을 적용한다. 놓기 직전 손가락이 펴지고 후속 자세가 끝나면 기존 팀 클립과 원래 LOD로 복귀한다.

1. `python -B Tests/lead_stand_hands.py`와 `python -B Tests/noon_a_front_row.py`가 소스 연결과 검사기의 정상·오류 표본을 확인한다. `Tests/lead_stand_salute.cpp`에서 각 투척자의 실제 궤적과 목표 손 위치도 검사한다.
2. Development에서 `-ArenaStandEncore` 또는 여기에 `-ArenaStandFilm`을 더해 새 로그 하나를 받는다. `python -B Tests/lead_stand_hands.py --log 파일`로 투척자·슬롯 두 쌍과 놓는 프레임의 실제 손바닥 오차 2cm 미만을 확인한다. 기존 `noon_a_front_row.py --log 파일`도 통과해야 한다.
3. 암전 전 꽃을 놓는 영상에서 손과 얼굴, 천, 손등이 교차하지 않는지 확인한다. 실제 스키닝과 손 오차는 UE 실행 전까지 미검증이다.

`STAND_PETAL_RELEASE` 로그는 긴 검사에서만 남긴다. 돌을 던진 좌석과 손 오차 계측은 그대로 유지한다.
