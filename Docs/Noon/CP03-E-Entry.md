# CP03-E-ENTRY · 서약 얼굴과 서문 밝기·계약문 구도 및 입장 전환

**#40 제출 · UE 5.9 화면 판정 대기**. [진행 중이던 E-Entry](https://github.com/SKYRPG8957/BBAEBIUS/issues/40#issuecomment-7850734343)를 CP03 `47570963b30c` 위에서 마쳤다. [A 확인](https://github.com/SKYRPG8957/BBAEBIUS/issues/40#issuecomment-7850882966)과 [#26](https://github.com/SKYRPG8957/BBAEBIUS/issues/26)에 따라 진행 중인 브랜치를 유지했다. CP04 [95e606f3100e](https://github.com/SKYRPG8957/BBAEBIUS/commit/95e606f3100e94438f7648376bbfa37c3475e714bb9fa5225a3c15f62c90a48e)와 A 통합 [d32dda3](https://github.com/SKYRPG8957/BBAEBIUS/commit/d32dda3bd3a05485b982284d197a926db9626cfbf3a8e00d861ad455f849dd59)에서 수정 전 `StoryCamera.inl`의 Git 객체는 `607342cf0bcc`로 같다. A가 이 커밋 한 건의 차이만 통합하면 된다. 다른 기기는 [#30 E 인계](https://github.com/SKYRPG8957/BBAEBIUS/issues/30) 최신 댓글에서 수신·제출 이력과 다음 #35를 확인한다.

## 바꾼 장면

- **Entry02 · 5.04초**. `ArenaMode.cpp`의 Oath 감산 뒤 `StoryView`가 왕과 같은 −0.68 EV로 다시 썼다. 기존 코드에서 전용 검사의 첫 밝기 조건이 실패했다. 서약 때만 −1.24 EV와 주 조명 302 lm를 적용한다. 왕은 기존 −0.68 EV, 인장은 −1.06 EV다. 두 컷 모두 540 lm를 쓰고 반사광은 계속 유지한다. 302/540 × 2^(−0.56) ≈ 0.379는 주 조명에 대한 계산값이다. 톤 매핑 이후의 실제 얼굴 휘도와 피부 색은 실기에서 판정한다.
- 카메라는 대화축 같은 쪽에서 뒤로 물린다. `ContractSet.inl`과 같은 절 동작을 기준으로 잡고, 유효한 `head` 소켓의 높이 변화만 40% 반영한다. 소켓이 없거나 위치가 멀면 기본 구도를 쓴다. 조명 포인터가 없을 때는 후처리만 바뀐다. 상대의 얼굴, 손, 발화 시간, 인장 동작은 유지한다.
- **Entry03·12 · 8.10초와 8.85초**. 글줄과 화면 가로축이 거의 평행하도록 비스듬한 시점을 줄이고 f/8을 사용한다. 16:9, 1600×900에서 `Court::charter` 정점 4,956개를 Seal 구간 60 Hz로 투영했다. 글줄과 테두리 전체는 높이 13.3~83.2%, 밀랍 외곽 하단은 최대 76.7%, 마지막 줄 중앙의 대문자 높이 최솟값은 18.62 px다. 인장 자막 기준선은 691/810이다. 손 가림·실제 글자 선명도·추가 음성 자막의 중복은 이 계산 범위 밖이다.
- **Entry04·05 · 10.94초와 13.42초**. 서문 준비 때 기존 +1.06 EV에 +0.52 EV를 더하고 주변부 감광을 줄였다. 12.22초 나팔부터 14.13초 걸음까지 추가분이 부드럽게 사라진다. 밖으로 나갈 때는 기존 밝기 전환과 경기장 +0.48 EV를 유지한다.

## 검사 결과와 한계

- 팀의 `ContractSet.inl`, `CourtPerformance.h`, `OathLetter.h`, `StoryEntrance.h`, `ArenaAudio.h`와 현재 리그만 사용한다. 새 모델·음성·영상·SDK·리타기팅·별도 광원 추가는 없다. 카메라의 소켓 조회는 서약 중에만 수행한다.
- 새 검사는 UE의 벡터·조명·소켓을 최소 대역으로 제공하고 실제 카메라 파일을 포함한다. 30/60/120 Hz 정속과 ¼속 총 28,995스텝에서 9컷, 화자별 턱 신호, 인장·나팔·문 멈춤 각 1회, 일시정지와 복귀, 전투 직전 위치·체력·시간과 첫 전진을 확인했다. 열 지점 건너뛰기 후 잔류 큐와 재시작도 검사했다. 독립 나팔 신호는 24 kHz 49,440샘플에 최대 0.925다. 82초 미디어 시계 종료와 조기 스킵은 각 1회 전환했다.
- 별도 CP04 사본에 [C04c](https://github.com/SKYRPG8957/BBAEBIUS/commit/ad13a287531974c6596c9106b2e2f2ee848b037bd30d2beb144223e2cb45381f)의 `Performance.h`와 `Tests/noon_c04.cpp`, [A 68e7fdb](https://github.com/SKYRPG8957/BBAEBIUS/commit/68e7fdb08082e35612f34d87821c42e4e313808764ea24e73f24b9cbff9b5751)의 `Tests/noon_e08b.cpp`와 `Tests/shield_break_view.cpp`, 이번 카메라와 전용 검사를 적용했다. Windows Clang 링크에 `-Wl,--stack,16777216`을 사용해 C++ 218종·Python 5건 통과했다. 이 보정은 고정본의 기존 검사와 Windows 기본 스택 문제를 분리하기 위한 것이다. 보정 파일은 이번 제출에 포함하지 않았다.
- [#22](https://github.com/SKYRPG8957/BBAEBIUS/issues/22)의 CP04 Windows 배포본은 변경 전 소스다. 별도로 영상 길이 82초, 1920×1080 24p와 48 kHz 스테레오, 시작부 현악과 내레이션을 확인했다. 수정한 장면의 UE 화면 승인은 별도로 남아 있다.

## A·B 실기 확인 순서

1. 통합한 UE 5.9 Win64 Development에서 `-ArenaTeamTest -ArenaFullBook -windowed -ResX=1600 -ResY=900`으로 번호별 장면과 `ARENA_TEAM_END failures=0`을 확인한다. `-ArenaEntryFilm`을 더한 별도 실행은 `Saved/EntryFilm`의 연속 프레임·`Mix48.pcm`을 쓴다. 두 실행의 캡처 방식이 다르다. 1920×1080, 21:9와 `-ArenaFast`에서도 같은 입력을 비교한다. 원본과 캡처는 팀 전용으로 보관한다.
2. 입장 시작을 0으로 놓고 같은 영상을 정속과 ¼속으로 본다. Entry01 2.15초 왕의 시선 → 02 5.04초 민우 얼굴·어깨와 입 모양 → 7.99초 눌림 → 03 8.10초 왕의 손과 인장 → 12 8.85초 잉크·밀랍·촛불 반사 → 04 10.94초 서문 그림자 → 05 13.42초 나팔 뒤 문 → 06 16.93초 통과 → 07 20초 상대 → 08 22.94초 민우 → 09 26.02초 중앙 → 10·11 조작으로 이어진다. 30 Hz 기준 F151~152, F239~247, F265~266, F328~329, F366~424를 특히 살핀다. 손과 도장 최대 간격 0.3 cm 미만, 밀랍 최소 간격 0.35 cm 미만, 프레임 58개 이상, 열린 문 4.5 m 초과를 `TeamCheck.inl` 로그와 대조한다.
3. **A 공통 HUD 확인**. `-ArenaTeamTest`는 `extendedStory`가 꺼진다. CP04에서 두 모드를 독립 대조하면 구형 첫 상대는 Murmillo(1), 일반 18전은 Secutor(5)이고 `G.card.school`과 `G.b.school`이 같다. [현재 공통부](https://github.com/SKYRPG8957/BBAEBIUS/blob/d32dda3bd3a05485b982284d197a926db9626cfbf3a8e00d861ad455f849dd59/Source/BBAEBIUS/ArenaMode.cpp#L2883-L2886)는 둘 다 M V R M I L L O·무르밀로로 표시한다. 일반 타이틀에서 시작한 Entry07도 보고 두 표기를 실제 병종에 맞춰 달라. 타이틀 ‘배민우의 콜로세움’, 영상 ‘배비우스의 서약’, 화자 ‘배민우’, 결과창과 녹음 호칭의 구분도 A가 확인한다. 이번 커밋은 공통부·대사·영상에 손대지 않았다.

## 재현과 검사 범위

```sh
mkdir -p Saved
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/cp03_e_entry.cpp -o Saved/test-cp03_e_entry
Saved/test-cp03_e_entry
```

Windows x64 Clang C++17에서 위 검사를 실행했다. 고정 CP03 원본의 구형 관중석 검사에서 `gallerySeatAngle`을 찾지 못한다. 별도 사본에 [A-CP4](https://github.com/SKYRPG8957/BBAEBIUS/commit/da957cffad55ae5abc9f70e9c8762a48f1e100f9737a91d34405becd583ed09b)의 `Tests/noon_a_cp4.cpp`와 `Tests/stand_silhouette.cpp` 두 파일만 대입하고 `bash Scripts/test.sh`로 C++ 126종, Python 5건 통과를 확인했다. 그 두 파일은 제출에 포함하지 않았다. UE 5.9 빌드·PIE·패키지 실기 검토 대기.
