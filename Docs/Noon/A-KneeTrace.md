# 손잡이와 정강이 거리

`-ArenaFootActionCheck -UseFixedTimeStep -FPS=60`에서 각 자세의 양쪽 무릎, 발목, 손잡이 기준점, 칼날 시작점과 칼 축을 캐릭터 원점 기준 미터로 기록한다. u와 v는 각각 날과 정강이 구간상의 최단점이다. `Tests/noon_a_knee_trace.py`와 `Tests/noon_a_walking_cut.py`에 같은 로그를 준다. 손잡이 수치는 축과 정강이 캡슐 사이 거리이며 손가락의 외형 여유를 뜻하지 않는다.
