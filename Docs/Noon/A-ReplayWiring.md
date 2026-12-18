# A · #41 Development 실행 검사 연결

`A-ReplayFlow` 다음에 이 단위를 적용한다. `ArenaMode.cpp`는 개발 빌드의 입력과 검수 경로만 바꾼다. 기존 전투, 보상, 키 처리와 판매 코드는 유지한다.

- HUD Tick에서 제목, 일시정지, 상점 처리 전에 검사 시간을 확인한다. `-ArenaVerify`와 `-ArenaReel`에만 적용한다.
- 일반 장면과 상점의 서로 배타적인 두 렌더 경로에서 각각 한 번 촬영한다. 첫 이미지 번호는 0이고 건너뛴 번호가 있으면 실패한다.
- 영상은 30fps 기준으로 한 장에 24kHz 모노 signed 16비트 800샘플, 1,600바이트다. 상점에 들어가고 승리 후 2.6초가 지나면 PCM 기록 결과와 실제 길이를 확인한다.
- 요청 전 기록한 파일 시각이 바뀌고 크기가 8,192바이트를 넘는 PNG만 인정한다. 마지막 이미지 기록까지 기다린다. 상태 정지, 출력 누락, 잘못된 순서, 예상한 승패 흐름 불일치 시 `ARENA_REPLAY_FAIL`에 이유와 프레임을 남기고 종료 코드 7을 요청한다.

## 재현

1. 독립 테스트 `Tests/noon_a_replay.cpp`와 `python -B Tests/noon_a_replay_wiring.py`를 실행한다. 원본 로그가 있는 로컬에서만 `--baseline Saved/CP03Review`를 더하면 16건 카메라 오류, 상점 1,751틱 시간 초과, 5승 정지와 Reel 종료 마커 누락을 대조한다.
2. UE Development에서 기존 `Scripts/VerifyArena.ps1 -Record`를 사용한다. 개별 실행은 `-ArenaVerify -UseFixedTimeStep -FPS=60` 또는 `-ArenaReel -UseFixedTimeStep -FPS=30`에 `-ResX=1920 -ResY=1080 -RenderOffscreen -nosound -unattended -log`를 더한다. 두 모드는 각각 실행한다.
3. 새 로그와 출력을 `python -B Tests/noon_a_replay_wiring.py --logs Saved/Verification --saved Packaged/Windows/BBAEBIUS/Saved`로 추가 확인한다. 본체 15개를 사용한 6회 이상 Chaos 전환, 첫 낙하 골반 높이 60cm 이하, 9개 정지 이미지, 프레임 번호와 PNG 완결성, PCM 길이와 무음 여부를 검사한다.
4. 첫 승리에서 상점으로 넘어갈 때 검은 화면, 사라진 장비, 잘린 대사, 반복되거나 빠진 프레임은 직접 판정한다. 기존 자동화는 촬영 전후 품질을 대신할 수 없다.

첫 UE 실행은 5승 상태에서 6전 패배와 1전 초기화까지 진행했고 599장·958,400바이트를 출력했다. 03·06번 자동 사진은 거래실 시계가 멈춰 암전이었다. 검수 입력 상태에서도 실제 방문의 빈 입력 시계를 돌리고 전환이 끝난 뒤 촬영한다. 실시간 다중 채널 믹스의 출력을 녹화용 24kHz 모노로 내린다. TechnicalTest가 분석에 쓰는 별도 모노 채널은 유지한다. 이 멤버가 빠진 첫 빌드의 C2065를 재현하고 복구한 뒤 Development 빌드와 정적 연결 검사를 통과했다. 공동 착장 규칙에 따라 긴 스토리의 보스만 장비 비트 32를 소개와 본 전투 내내 유지한다.
