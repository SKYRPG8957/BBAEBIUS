# A · 실기 발 걸림 점검

`FootTrip.h`와 `FootTripView.inl`을 먼저 적용하고 이 점검 파일을 넣은 뒤 `ArenaMode.cpp` 연결을 적용한다. UE 5.9 개발 빌드에 `-ArenaFootTripCheck -UseFixedTimeStep -FPS=60 -NoVSync -unattended -log`를 붙인다. 다른 자동검사 옵션과 함께 쓰지 않는다. Shipping 빌드에는 이 점검 코드가 들어가지 않는다.

모래와 상판 각각에서 자기 팔과 상대 팔을 한 번씩 검사한다. 40프레임에 기존 방패 테스트와 같은 팔 피격 두 차례를 가한다. 실제로 떨어진 팔이 바닥에 0.20초 이상 머문 경우에 한해 175프레임에 연기자를 출발 위치로 옮긴다. 물체를 재배치하지 않는다. 205프레임부터 이동키만 사용한다. 팔을 놓쳤거나 발이 빗나가면 실패로 남긴다.

- `ARENA_TRIP`의 walker, owner, part와 각 `ARENA_TRIP_CASE`의 결투 번호를 대조한다. 접촉 1회, 낙상, 낮은 자세와 기상, 기존 부상 유지, 새 타격 미발생, 같은 물체 이동 0.8 cm 초과를 모두 만족해야 한다.
- `Saved/FootTrip_장면번호_프레임.png`의 착지 직후, 발 접촉, 휘청임, 낙상 및 기상을 육안으로 확인한다. `ARENA_TRIP_END failures=0`은 물리·상태 검사의 통과 조건이다. 실패 시 프로세스는 5로 종료한다.
- 루트에서 `c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/lead_foot_trip_check.cpp -o tripcheck`를 빌드해 실행한다. 검사용 좌표로 정상 4건과 물체 없음, 움직이지 않음, 공중, 소유자 불일치, 추가 타격, 다른 물체로 교체 등 거부 24건을 확인했다. UE 5.9 실행 및 화면 판정은 별도다.

- 공통 기술 검사의 Trial과 이 검사에서 읽는 Crossing을 구분했다. 정상 조건에서 이중 접촉과 이동량 0.8cm 경계도 거부해야 한다.
