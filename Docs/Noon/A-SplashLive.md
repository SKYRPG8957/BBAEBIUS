# 피격 순간의 방향과 방울

기존 상처와 흙 입자 사이에 같은 메시 업로드를 사용한다. 팔·다리·몸통·머리의 상처가 방울을 내지 않았을 때는 궤적도 없다. `-ArenaFootActionCheck -ArenaStepDetail`에서 실제 접촉 직후를 두 프레임 간격으로 찍고 `-ArenaStepGrip`으로 반대편을 비교한다. `-ArenaStepMiss`는 출혈 없는 대조군이다. 결과 로그를 `Tests/noon_a_splash_live.py`로 확인한다. 최초 충격 뒤 별도 출혈이 없는 이 경로에 대한 수명 검사다.
