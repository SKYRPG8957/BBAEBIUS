# 카메라 및 무기 파손 검사 경로

게임 코드 통합 후 두 검사가 옛 호출 위치를 찾았다. 카메라는 서막 별도 카메라를 통과로 치지 않고 전투 화면의 PlaceArenaCamera가 실제 변환을 적용한 뒤 녹화하는지 확인한다. 무기 검사는 업그레이드 장식을 적용한 최종 메시를 파손 렌더러가 읽는지 본다. 이 두 검사에는 플레이 동작 변경이 없다.

저장소에서 python -B Tests/noon_a_replay_wiring.py 와 python -B Tests/lead_armory_gear.py 를 실행한다. Zig에서는 후자에 --zig 다음 실행 파일 경로를 넣는다. 녹화본과 시각 품질은 별도 UE 검수 대상이다.
