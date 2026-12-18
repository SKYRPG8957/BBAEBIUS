# B1 · 검투사 버릇을 읽는 전술 AI

`Sand::ReadOpponent`는 관찰자 한 명의 전술을 제안한다. 예를 들어 민우가 다리 찌르기와 받아치기를 두 번 번갈아 성공하면 다음 다리 찌르기에 대비한다. 실제로 다시 다리를 찌르면 다음에는 받아치기를 유도하는 페인트를 제안할 수 있다. 제안만으로 공격, 가드, 피해나 행동 시간이 바뀌지는 않는다.

## 통합 순서

1. `Duel.h`의 `namespace Sand` **앞**에서 `ReadOpponent.h`를 포함하고 `Game`에 NPC용 인스턴스를 둔다. `Game::round()`에서 무기를 정한 뒤 `beginRound(seed, b.weapon, a.weapon)`을 매번 호출한다. 같은 레벨을 다시 시작해도 초기화한다. 시드는 별도의 32비트 부호 없는 값이며 `Game::rng`를 소모하지 않는다. 경기 중에는 판정 전에 `setWeapons(b.weapon, a.weapon)`을 호출한다. 어느 쪽이든 무기 ID가 바뀌면 기록, 대기 시간과 난수열이 초기화된다.
2. 시간은 일시정지를 제외한 `roundTime` 초다. `Game::strike`에서 민우의 공격이 실제 타격 시점에 도달하면 `recordAttack(roundTime, f.move, f.target)`을 한 번 호출한다. `Whoosh` 직후라면 빗나간 공격도 포함된다. `Move` 0~6과 `Zone` 0~3을 사용한다. 키 입력, 충전, 예약 공격과 타격 전 취소는 전달하지 않는다.
3. 민우가 방어한 경우만 `recordDefense(roundTime, result)`를 호출한다. NPC 공격이 거리와 방향 검사를 통과한 뒤 회피로 무효화되면 `Defense::Dodge`, `d == 0`이면 `timed`에 따라 `Defense::Parry` 또는 `Defense::Block`이다. 방패를 들고 있는 프레임마다 기록하지 않는다. 두 기록 함수는 같은 시각의 중복, 역순, 잘못된 값을 거부하면 `false`를 반환한다.
4. `Game::update`의 기존 `reading()` 처리 뒤, `think <= 0`인 근접 의사 결정에서 `suggest(roundTime, b.skill, b.trauma.fatigue, canGuard, canFeint)`를 호출한다. 숙련도와 피로는 0~1이다. 전투 중이고 두 사람이 살아 있으며 NPC가 행동 가능한 경우로 제한한다. 방패 팔 상실, 가드 부족, 균형 붕괴 시 가드 전환을 막고 공격 회복 중이거나 포복 중이면 페인트를 막는다. 기존 받아치기와 빈틈 규칙을 우선한다.

| 반환한 `Advice.tactic` | 통합할 동작 |
| --- | --- |
| `None` | 기존 AI 선택을 유지한다. |
| `SwitchGuard` | 예상한 `move`와 `zone`에 대비해 가드를 전환한다. 자동 받아치기나 확정 방어는 부여하지 않는다. |
| `Feint` | 예상한 `defense`를 유도할 준비 동작만 보인다. 실제 공격 판정과 구별한다. |

## 판정과 검증

- 최근 9건에서 같은 동작 3회, 두 동작 또는 세 동작의 두 주기를 찾는다. `confidence(now)`는 0.7에서 추가 일치마다 0.1씩 최대 1까지 오른다. 패턴이 끊기면 다시 판정한다. 마지막 관찰 0.75초 후부터 선형 감쇠하며 3.5초가 지나면 잊는다.
- 반응 지연은 0.14~0.70초, 제안 성공 후 대기는 1.15~2.60초다. 관찰 한 건마다 난수 한 개만 사용한다. 허용된 첫 판단이 실패해도 새 관찰 전에는 재시도하지 않는다. 수치는 게임 밸런스용이다.
- 저장소 루트에서 `Saved`를 만든 뒤 `c++ -std=c++17 -Wall -Wextra -Werror -O2 Tests/read_opponent.cpp -o Saved/read_opponent`와 `Saved/read_opponent`를 실행한다. 이 검사는 기존 `bash Scripts/test.sh`와 별도로 실행한다.
- MSVC와 Clang에서 독립 검사 통과. 30·60·120Hz의 시드 42 제안 비트열은 모두 `c8f8`이었다. 같은 찌르기 3회 후 256개 시드에서 가드 전환은 초보 61회, 숙련자 175회, 최대 피로 숙련자 42회였다. 기존 회귀 검사와 UE 5.9.0 Win64 Development 게임 빌드도 통과했다. 새 헤더를 강제로 포함한 `ArenaMode.cpp`의 별도 컴파일도 통과했다.
- 이번 브랜치에는 공통 코드 연결과 에셋 변경이 없다. 기존 자동 대전 1,200회는 연결 전 결과다. 에디터 빌드는 .NET Framework SDK를 찾지 못해 중단됐다. PIE, 패키지 실행과 실제 페인트 동작은 미검증이다.
