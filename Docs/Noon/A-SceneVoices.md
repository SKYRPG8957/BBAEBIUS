# 녹음 수신과 재생표

원본 파일은 팀 초안에서 받고 비공개 사본의 CSV에서 이름을 유지한다. 하나의 장면 키에 여러 ID를 지정하면 음성 은행이 연속 반복과 재사용 간격을 관리한다. WAV가 없는 항목은 자막만 쓸 수 있다. 빈칸을 다른 배역의 녹음으로 채우지 않는다.

| 장면 | event | 사용 조건 |
|---|---|---|
| 계약 | intro.king · intro.oath | 왕 제안과 민우의 맹세, 다음 쇼트에서 종료 |
| 입장 | intro.prepare · intro.rival · intro.minwoo | 준비실, 상대, 주인공. 나팔에는 발화 중단 |
| 보스 | boss.02 · boss.04 · boss.06 · boss.08 · boss.11 · boss.13 · boss.16 · boss.18 | 기존 등장 연출의 호명 시점. 공통 대체는 boss.announce |
| 재촉 | king.urge | 교전 정체 때만, 세션을 나가면 사라짐 |
| 관중 | crowd.jeer · crowd.throw · crowd.counter · crowd.streak · crowd.cheer | 각 관중 사건당 한 번 |
| 피격 | hero.chest · hero.arm · hero.leg · hero.head · rival.chest · rival.arm · rival.leg · rival.head | 지상 생존자만. 부위 미지정이면 hero.hit 또는 rival.hit |
| 전투 | hero.spent · rival.spent · combat.parry · combat.block · horse.flee | 탈진은 회복 후 다시 허용 |
| 결과 | result.victory · result.defeat | 판정 후 관중 결과 이벤트에 동기화 |
| 상점 | shop.greet · shop.insufficient · shop.sale | 대화, 거절, 실제 결제. 물러서거나 잘 때 종료 |

테스트는 `Tests/noon_a_voices.cpp`로 가상 300개 행과 UTF-8, 무음, 역할, 피격, 화면 이동과 재사용을 확인한다. 이 검사는 녹음 수신이나 연기 품질을 보증하지 않는다. 지나치게 긴 테이크는 장면 길이에 맞춰 분리하고, 부상 신음과 짧은 군중 소리는 자막을 생략할 수 있다.

## CP04의 추가 대사

실제 공격 번호와 회피 시작에만 hero.strike, hero.thrust, rival.strike, hero.evade가 반응한다. 양측의 guard는 막은 사람을 기준으로 나눈다. 비슷한 동작을 연타해도 3.5초 안에 다른 기합이 난입하지 않는다. 목숨이 위태로울 때와 지속 출혈, 추위, 낙상, 승마는 결투 구간에 한 번씩 허용한다. 채널이 비어야만 배경 대사를 시작한다.

우승 시 ending.summit, ending.ash, ending.wind, ending.sorry는 절대 시간에 맞춘다. 할머니의 대사와 트림을 위해 가운데 구간을 비워 둔다. 사망 시 우승 대사를 재생하지 않는다. 대사 창에 맞지 않는 배역, 중간에서 잘린 문장, 기존 5경기 예전 규칙 안내는 포함하지 않는다. 음성은 팀 전용 빌드 폴더에만 둔다.
