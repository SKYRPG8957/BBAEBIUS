# A · #45 개발 빌드 1차

- ArenaMode.cpp에서 기존 낙수와 새 궤적이 동일한 ImpactLocation을 읽는다. 상처가 분리된 뒤에는 남은 뼈의 부착점을 사용한다. 카메라·자갈 통합 전 같은 메시 섹션에 넣는다. 교량은 DeckZ, 경기장은 지면을 쓴다.
- Tests/flow_in_scene.cpp, impact_flow, noon_d02, cp03_a_touch, impact_check 통과. UE 5.9 Win64 Development 빌드 및 -ArenaImpactCheck -ArenaImpactFilm -UseFixedTimeStep -FPS=60 -RenderOffscreen -ResX=1280 -ResY=720에서 4건 판정 오류 0. 팔 두 번째 접촉에서는 69개 누적, 체력 52.65. 가슴 1회 24개, 둔기·방어의 새 출혈 0. 3개 재생 구간 297장·9.9초, 방어는 로그로만 확인.
- 첫 화면 판정은 재작업. 69·78번 근접에서 가닥이 긴 가시처럼 보이고 피부와 갑옷 사이의 떨어진 경계가 어둡다. 길이와 말단·표면을 다듬고 D09의 실측 상처 좌표를 연결한 뒤 별도 검수한다. 현재 검사는 궤적 추정 경로이며 일반 시점 손맛과 C09a 실측 검사는 별도다. 개인 식별 캐릭터가 담긴 영상은 공개하지 않는다.
