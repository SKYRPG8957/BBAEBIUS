# 방패가 깨진 뒤 재공격

기존 검수에서는 방패가 부서진 다음 1.15 m에서 같은 횡베기를 세 차례 허공에 반복했다. 새 재현은 첫 공격 뒤 상대가 서 있는 공간에서 상단, 반대편, 하단으로 궤적과 거리를 바꿔 본다. 처음 서는 위치 이후에는 이동 키로만 접근하고 파손, 방어 해제, 추가 명중과 체력은 게임이 결정한다. 검 파손 후 짧아진 사거리 시험은 유지한다.

Tests/noon_a_guard_follow.cpp로 접촉 없는 입력을 검사한다. 개발 빌드 `-ArenaFractureCheck -ArenaFracturePlan=6 -ArenaMaceRange=1.82 -ArenaMaceYaw=0 -ArenaMaceHold=16 -ArenaMaceLine=1 -UseFixedTimeStep -FPS=60`에서 양쪽 ARENA_FRACTURE_CASE의 passed, errors, follow와 착지를 검토한다.
