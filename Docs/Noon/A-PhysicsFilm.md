# 낮은 공격과 발걸림 녹화

낙상 시 실제 스켈레탈 메시를 방패 접촉에 넘긴다. 개발 빌드에서 `-UseFixedTimeStep -FPS=60 -NoSound -RenderOffscreen`을 공통으로 사용한다. `-ArenaStepFilm -ArenaStepGrip`은 고정 상대에게 입력한 다섯 공격을 730프레임, `-ArenaRivalTripCheck -ArenaTripFilm`은 분리물을 배치한 뒤 두 단계 AI가 자기 팔로 접근하는 과정을 854프레임 저장한다. 각 장면의 시작 위치와 분리물은 재현을 위한 시험 조건이다. 출력은 프로젝트 Saved 아래 StepFilm과 TripFilm 폴더이며 믹서는 게임 내 스테레오 PCM을 48 kHz로 기록한다.

`python -B Tests/noon_a_physics_film.py 경로/StepFilm 경로/TripFilm`은 연속 프레임 수, 파일 형식과 믹스 길이를 확인한다. 육안 접지와 피격 위치는 별도로 확인한다. 녹화나 원음을 커밋하지 않는다.
