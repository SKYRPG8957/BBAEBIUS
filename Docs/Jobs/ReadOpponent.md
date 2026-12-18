# B1 · 검투사 버릇을 읽는 전술 AI

`Sand::ReadOpponent`는 관찰자 한 명의 전술을 제안한다. 예를 들어 민우가 다리 찌르기와 받아치기를 두 번 번갈아 성공하면 다음 다리 찌르기에 대비한다. 실제로 다시 다리를 찌르면 다음에는 받아치기를 유도하는 페인트를 제안할 수 있다. 제안만으로 공격, 가드, 피해나 행동 시간이 바뀌지는 않는다.

## 통합 순서

1. `Duel.h`의 `namespace Sand` **앞**에서 `ReadOpponent.h`를 포함하고 `Game`에 NPC용 인스턴스를 둔다. `Game::round()`에서 무기를 정한 뒤 `beginRound(seed, b.weapon, a.weapon)`을 매번 호출한다. 같은 레벨을 다시 시작해도 초기화한다. 시드는 별도의 32비트 부호 없는 값이며 `Game::rng`를 소모하지 않는다. 경기 중에는 판정 전에 `setWeapons(b.weapon, a.weapon)`을 호출한다. 어느 쪽이든 무기 ID가 바뀌면 기록, 대기 시간과 난수열이 초기화된다.
2. 시간은 일시정지를 제외한 `roundTime` 초다. `Game::strike`에서 민우의 공격이 실제 타격 시점에 도달하면 `recordAttack(roundTime, f.move, f.target)`을 한 번 호출한다. `Whoosh` 직후라면 빗나간 공격도 포함된다. `Move` 0~6과 `Zone` 0~3을 사용한다. 키 입력, 충전, 예약 공격과 타격 전 취소는 전달하지 않는다.
3. 민우가 방어한 경우만 `recordDefense(roundTime, result)`를 호출한다. NPC 공격이 거리와 방향 검사를 통과한 뒤 회피로 무효화되면 `Defense::Dodge`, `d == 0`이면 `timed`에 따라 `Defense::Parry` 또는 `Defense::Block`이다. 방패를 들고 있는 프레임마다 기록하지 않는다. 두 기록 함수는 같은 시각의 중복, 역순, 잘못된 값을 거부하면 `false`를 반환한다.
4. `Game::update`에서 두 사람이 살아 있는 전투 중, 기존 `reading()` 처리 뒤 `think <= 0 && dist < 2.26f`인 근접 판단에 `suggestFor(roundTime, b, opening > 0)`를 사용한다. NPC가 행동 불능, 포복, 넘어짐, 받아치기 중이거나 민우의 반격 기회가 열리면 제안을 보류한다. 방패 팔이 없거나 가드가 15 미만이면 가드 전환을, 공격 회복 중이면 페인트를 막는다. 독립 호출은 `suggest(now, skill, fatigue, canGuard, canFeint)`이며 숙련도와 피로는 0~1이다.

| 반환한 `Advice.tactic` | 통합할 동작 |
| --- | --- |
| `None` | 기존 AI 선택을 유지한다. |
| `SwitchGuard` | 예상한 `move`와 `zone`에 대비해 가드를 전환한다. 자동 받아치기나 확정 방어는 부여하지 않는다. |
| `Feint` | 예상한 `defense`를 유도할 준비 동작만 보인다. 실제 공격 판정과 구별한다. |

## 판정과 검증

- 최근 9건에서 같은 동작 3회, 두 동작 또는 세 동작의 두 주기를 찾는다. `confidence(now)`는 0.7에서 추가 일치마다 0.1씩 최대 1까지 오른다. 패턴이 끊기면 다시 판정한다. 마지막 관찰 0.75초 후부터 선형 감쇠하며 3.5초가 지나면 잊는다.
- 반응 지연은 0.14~0.70초, 제안 성공 후 대기는 1.15~2.60초다. 관찰 한 건마다 난수 한 개만 사용한다. 허용된 첫 판단이 실패해도 새 관찰 전에는 재시도하지 않는다. 수치는 게임 밸런스용이다.
- 저장소 루트에서 `Saved`를 만든 뒤 `c++ -std=c++17 -Wall -Wextra -Werror -O2 Tests/read_opponent.cpp -o Saved/read_opponent`와 `Saved/read_opponent`를 실행한다. 이 검사는 기존 `bash Scripts/test.sh`와 별도로 실행한다.
- MSVC와 Clang 독립 검사 및 기존 회귀 검사 통과. 30·60·120Hz에서 시드 42 제안 비트열은 모두 `c8f8`이다. 같은 찌르기 3회 후 256개 시드에서 가드 전환은 초보 61회, 숙련자 175회, 최대 피로 숙련자 42회였다. `Game::tick`으로 예약 취소, 충전 중 회피, 타격 전 중단, 방패 유지와 실제 방어를 구분했다. 소리 플래그는 공격자가 하나인 테스트에서만 사용한다.
- 별도 임시 빌드에서 위 호출부를 연결해 제안만 집계했다. 기본 대전 600회와 전장 600회에서 가드 전환 2,312건, 페인트 237건이 나왔다. 1,200회 모두 연결 전과 종료 상태, 라운드, 양측 체력, 게임 난수와 경과 시간이 일치했다.
- UE 5.9 Win64 Development 게임과 에디터 빌드, 새 헤더를 포함한 `ArenaMode.cpp` 별도 컴파일 통과. 에디터는 임시 AutoSDK로 .NET Framework SDK 4.6.2를 사용했다. `-game -nullrhi -ArenaInputTest`는 필수 `/Game/Headland/Surfaces/M_Silt`가 없어 시작 시 중단됐다. 이 브랜치는 공통 코드와 에셋을 변경하지 않는다. PIE, 패키지 실행과 실제 페인트 동작은 미검증이다.
