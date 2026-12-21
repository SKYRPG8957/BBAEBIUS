# P2 · 결투 사건 재생과 회귀 비교

시합마다 `MatchTimeline<용량>`을 한 개 둔다. 기본값은 512건이다. Duel의 확정된 공격 개시·접촉·방어·낙상 전환 및 Spectacle과 Climate의 상태 변경 직후 `record({seconds, kind, actor, part, value})`를 발생 순으로 호출한다. 시간은 시작 이후 초, actor는 0 환경·1 민우·2 상대, part는 부위 번호(없으면 -1), value는 종류별 정수 코드다. 같은 시각에는 호출 순서를 보존한다. 음수·비유한 값과 시간 역행은 거절한다.

`replay(begin, end, visitor)`는 시작 포함·끝 제외 범위를 원래 사건 번호와 함께 읽는다. 게임을 다시 실행하지 않는다. `compare(other, tolerance)`는 두 기록에서 처음 다른 시간 또는 사건, 한쪽이 끝난 위치를 돌려준다. 초 단위 허용차 이내에도 사건 순서와 내용은 정확히 비교한다. index는 남아 있는 구간의 0 기반 순번, sequence는 최초 기록부터의 순번이다.

용량을 넘으면 오래된 순서로 교체한다. 유실 수가 다르면 LostHistory이며 위치 비교는 무효다. 같은 수만큼 버렸어도 truncated가 참이면 보존된 구간에만 결과가 적용된다. at의 포인터는 쓰기 전까지만 사용한다. 재시작 시 reset한다. 빈 기록·동시 사건·틱 경계·원형 교체·재시작 및 고정 시드의 여섯 사건 종류와 최초 불일치를 검사했다. 실시간 공통 호출 연결과 장기 저장은 포함하지 않는다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/match_timeline.cpp -o Saved/match_timeline`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
