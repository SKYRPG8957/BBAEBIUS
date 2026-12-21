# E2 · 갈기와 꼬리의 젖음과 흔들림

말마다 `ManeRain`을 유지한다. ArenaMode.cpp에서 Coat.Animate 호출 전, 보이는 섬유의 갱신 주기와 별개로 `step(dt, air)`를 호출한다. dt는 초다. 정지는 0, 긴 정지에서 복귀하는 한 번의 입력은 0.5초까지만 반영한다. 말 교체나 경기 초기화에 `reset()`을 쓴다.

speed는 속력, windForward와 windRight는 말의 앞과 오른쪽으로 흐르는 바람(m/s)이다. rain과 snow는 Climate 강수, sun은 일사, cover는 차폐율, thaw는 별도의 해빙 정도로 모두 0~1이다. 이미 차폐한 강수에 다시 차폐를 적용하지 않는다. 쌓인 눈은 녹거나 바람에 떨어지며 녹은 양만 물기에 합친다. 뿌리 물기의 일부가 끝으로 흘러가고, 처마는 강수와 직사광을 막는다.

Weather.inl의 FHorseCoat에서 `state()`의 root와 tip을 갈기 길이 방향으로 보간하고 tail을 꼬리에 쓴다. wet·powder·clump·sag·rebound는 물기·눈·뭉침·처짐·반동 가중치(0~1)다. trail과 sway는 뒤·오른쪽 방향의 부호 있는 변위 가중치, Rate는 초당 변화량이다. 길이를 곱해 끝에 가산하고 모근 위치는 고정한다. 기존 속력 기반 흔들림과 중복 적용하지 않는다.

30/60/120 Hz의 돌풍과 정지, 가속 상한, 처마와 일광 건조, 해빙과 재설정을 검사했다. 건조율과 스프링은 연출값이다. 실제 갈기 간격과 젖은 머티리얼의 반사는 통합 후 조정한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/mane_rain.cpp -o Saved/mane_rain`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
