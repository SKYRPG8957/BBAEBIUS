# A · 창 시험의 형상별 최저점 진단

개발 빌드에서 `-ArenaPoleCheck -ArenaPoleGround -ArenaLooseProbe`로 실행한다. 최초 배치, 지면 안착 대조, 접촉, 이탈, 착지와 마지막 순간의 `ARENA_POLE_SURFACE`를 확인한다. 이 진단은 배치, 카메라, 입력, 속도, 충돌 조건, 통과 조건에 관여하지 않는다.

상자의 여덟 모서리와 각 캡슐의 중심·수직 투영 길이·반경으로 최저점을 독립 계산한다. count는 유효한 형상 개수다. lowest=0은 상자이며 1~4는 부가 캡슐이다. min_mm과 sensor_mm은 각각 독립 측정과 발걸림 어댑터의 실제 바닥 기준 최저점이다. root_mm은 상자만의 값이며 caps_mm에서 count에 포함되지 않는 값은 무시한다. 실제 메시 높이는 같은 part 번호의 LOOSE_SURFACE와 함께 확인한다.

`Tests/noon_a_pole_surface.cpp`에서 기존 4cm 지면 간격, 하단이 모래에 닿는 네 캡슐을 각각 선택한 경우, 360개 방향과 비정상 개수를 시험했다. UE 캡처는 별도 검증한다.
