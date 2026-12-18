# A · 방패 반동과 흉갑 피격 연결

양쪽 칼날의 스윕과 낙하 무기를 평가한 다음에 부착된 장비의 반동을 표시한다. 그 결과를 같은 프레임의 두 번째 공격에 입력하지 않는다. 실제 피격 번호를 한 번만 소비해 갑옷 정점을 갱신한다. 상처는 보이는 판금 표면에서 표시하고 새 시합은 원래 형상을 복원한다. 피부 아래의 본체 메시를 직접 절단하지 않는다.

`python -B Tests/noon_a_live_contact.py`는 공통 호출 순서를 확인한다. UE 5.9 Development에서 `-ArenaSurfaceCheck -UseFixedTimeStep -FPS=60`의 로그를 추가 인자로 주면 실측 여부와 최종 오류 수를 검사한다. 방패의 접촉과 화면은 -ArenaFractureCheck에서 별도로 확인한다.
