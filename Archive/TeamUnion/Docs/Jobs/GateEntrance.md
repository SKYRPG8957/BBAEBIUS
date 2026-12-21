# L2 · 결투 전 입장과 시합 개시

ArenaMode.cpp의 타이틀 종료·다음 시합·재도전에서 Game::round가 끝난 직후 `begin(serial, game, doorA, doorB, skipHeld)`로 시작한다. serial은 레벨과 별도로 매 시도 증가시키고, 양쪽 문 시작점은 월드 m다. 이미 진행 중인 결투나 중복 번호는 거절한다. 최종 위치는 실제 라운드 배치에서 복사한다. 연출용 진입 거리가 짧으면 기존 2.35초, 길면 보행·기마에 맞춰 이동 구간만 연장한다.

기존 Entrance 카운트다운 자리에 `step(dt초, skip, paused)`을 호출한다. 양쪽 gateA와 gateB(0~1), Stage에 따라 문·선수 소개·관중 대기·이동·닫기를 연출한다. controls가 거짓인 동안만 표시용 a와 b, mountedA와 mountedB를 쓴다. 실제 Duel은 멈춘다. camera가 참인 동안만 cameraPhase로 입장 카메라를 제어한다. 이후에는 즉시 Director에 맡긴다.

start는 개시 틱에만 참이다. consumed인 입력을 공격이나 무한전 선택으로 재사용하지 않는다. 긴 틱은 playSeconds만 Duel에 전달한다. 일시정지 중 입력을 누른 채 복귀해도 새 누름까지 기다린다. 메뉴 이탈 시 cancel한다. 모든 구간 건너뛰기와 자연 종료, 반복 입력, 정지, 저프레임, 기마와 재시도, 조작권 반환을 검사했다. 문 충돌·문턱 높이·진입 경로는 실제 맵에서 확인한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/gate_entrance.cpp -o Saved/gate_entrance`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
