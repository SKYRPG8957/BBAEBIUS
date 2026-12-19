# A · 출정 중 전투 입력 차단과 장비 보존
실제 상점을 나가면 스토리 서문이 열린다. 첫 계약의 상대 소개는 한 번만 나오고 이후 전투는 상대별 소개로 넘어간다. 건너뛰기와 일시정지 동안 공격을 예약하지 않는다. 자막 밑 바탕은 픽셀 경계를 공유해 가로줄을 줄인다.

Development -ArenaVaultCheck -ArenaVaultBout=3 -UseFixedTimeStep -FPS=30의 로그를 Tests/noon_a_vault_live.py로 검사한다. 3은 일반 상대, 7은 기마대, 18은 마지막 상대다. 실기와 음성 재생은 별도로 확인한다.
