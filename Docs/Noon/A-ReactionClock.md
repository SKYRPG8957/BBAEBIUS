# 같은 키 입력으로 피격 직후의 실제 뼈 비교

-ArenaFootActionCheck -ArenaStepPOV -UseFixedTimeStep -FPS=60과 -ArenaFootActionCheck -ArenaStepPOV -ArenaStep120 -UseFixedTimeStep -FPS=120으로 실행한다. 두 번째 실행은 조작과 라운드 초기화를 기존 시점에 한 번만 주고 입력·공격·포즈·음성 시간을 1/120로 맞춘다. 60 Hz 프레임 번호와 추가 반 프레임을 구분하며 연속 녹화는 원래 60 Hz만 사용한다.

실측 신호와 애니메이션 명령, 완료된 뼈, 실제 다리 관절의 네 기록을 서로 대조한다. 타격이 애니메이션 명령을 보낸 뒤 판정되는 경우 첫 프레임에 즉시 움직였다고 결론 내리지 않는다. 관측은 상대가 한 명인 개발용 재현에 한정하며 일반 실행에는 적용하지 않는다.
