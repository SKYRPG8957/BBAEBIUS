# H1 · 무기와 방패가 닿는 순간의 반응

Impact.inl의 실제 충돌체 쌍마다 `SteelContact`를 하나 보관한다. 휘두르는 무기와 방패 테두리·갑옷이 만날 때 대표 접점 하나를 선택해 `touch(dt, point, normal, a, b, rain)`을 호출한다. dt는 초, point는 월드 m, normal은 B에서 A로 향하는 법선이다. 각 Side에는 형태, 접촉면 재질과 해당 지점 속도(m/s, 회전 포함)를 넣는다. 순서를 뒤집을 때 법선도 뒤집는다. rain은 0~1이다.

접촉이 없는 틱에는 `separated(dt)`로 잔진동과 이탈 시간을 갱신한다. 45 ms 미만의 이탈은 같은 접촉으로 처리한다. 일시정지는 호출을 멈추고 장비 교체·분리·새 라운드에는 `reset()`한다. onset일 때만 튕김·불꽃·타격음을 한 번 재생한다. slideDirection은 접선 방향, deflection은 A의 시각적 반동 방향과 세기다. slide, bounce, vibration(진폭), sparks, hitSound, scrapeSound는 0~1 연출 가중치다. 미끄러지는 동안 마찰음은 유지한다. 기존 Clash와 소리를 이중 재생하지 않는다.

정면·스침·재질·빗속·순서 반전, 30/60/120 Hz 재접촉과 Game의 방어 수치·체력 불변을 검사했다. Duel의 피해·가드·판정에는 적용하지 않는다. 재질별 계수는 연출 설정이며 접점 선정과 진동 파형, 음색과 불꽃 수량은 통합 시 확인한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/steel_contact.cpp -o Saved/steel_contact`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
