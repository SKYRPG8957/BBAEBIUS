# A · 화면 중앙과 공격 방향

CP03 `47570963b30c`의 #42 입력 단위다. 순서는 Input → Duel → Motion → C08a·C09a → Live → UE → Guide다. Live와 UE에 C08a `7fb3b3b1b9cc`와 C09a `7a2ed74694fb`가 필요하다.

[Warhorse 원작 전투 소개](https://www.youtube.com/watch?v=3c_ANy-4TS4)의 공격·방어 연계와 [원작 출시 당시 전투 설명](https://store.steampowered.com/news/posts/?appids=379430&enddate=1518714924)의 다섯 방향을 참고했다. [플레이어 안내](https://forum.kingdomcomerpg.com/t/how-to-swordfighting/41139)에서 공격 전 방향 바꾸기와 [찌르기 입력](https://forum.kingdomcomerpg.com/t/how-do-you-thrust-middle-after-a-slash-on-m-kb/43457)을 대조했다. 팀의 기존 C04 동작을 배치하고 중앙에 선택된 방향 하나만 표시한다.

- 1인칭에서 일반 마우스 이동은 시야를 돌린다. 최근 0.26초의 방향을 첫 베기에 사용한다. 공격을 누르고 움직이면 시야를 유지하며 준비 방향을 바꾼다.
- 3인칭에서는 휠 버튼을 누른 동안 방향을 고른다. 움직이거나 공격하지 않고 175ms 안에 떼면 한 번 상대를 본다. 드래그나 홀드 종료 시 카메라는 돌아가지 않는다.
- 화면 중앙을 원점으로 둔다. 감도·반전 적용 뒤 가로와 위쪽 이동량을 라디안 단위로 한 번 누산한다. 반경 0.020까지 작은 흔들림을 무시하고 0.055에서 제한한다. 경계에선 기존 방향에 작은 가중치를 둔다.

`Tests/noon_a_direction_input.cpp`를 C++17, -Wall -Wextra -Werror -O2 -UNDEBUG로 검사했다. 30·60·90·120·144·240Hz, 반전, 탭·홀드, 궤도 변경, 비정상 값 초기화가 통과했다. 실제 마우스 DPI와 화면 확인은 UE에서 진행한다.
