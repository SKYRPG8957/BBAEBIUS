# A 기마 10-qa · 개발 전용 기마 실화면 재현

CP03 `47570963b30c`를 기준으로 한다.

01~06 적용 후 UE 5.9 Development에서 `-game -ArenaRideCheck -RenderOffscreen -unattended -nosplash -NoSound -ResX=1280 -ResY=720 -windowed -stdout -FullStdOutLogOutput`로 실행한다. 기본은 옆에서 본 핵심 프레임 PNG 29장이다. `-ArenaRidePOV`를 추가하면 플레이어 카메라로 관찰한다. `-ArenaTechFilm`을 추가하면 14초 동안 30fps PNG 420장과 24kHz 16비트 모노 `Soundtrack.pcm`을 저장한다. `Saved/RideCheck/<GUID>/`는 로컬 확인용으로 유지한다.

## 독립 검사

`Tests/lead_ride_check.cpp`를 C++17, 최적화 O2, 단언 활성으로 실행한다. 동일한 60Hz 입력 시나리오를 실행해 저속 3.60m/s와 고속 16.27m/s, 피격 329·427·525프레임, 체력이 처음 줄어드는 676프레임과 비주시 적의 반격 824프레임을 확인했다. 독립 검사는 프레임 저장과 렌더링을 수행하지 않는다.

## 통합과 검수

로그에서 `ARENA_RIDE_BEGIN`, 각 `TECH_CHECK` 및 `ARENA_RIDE_END failures=0`과 출력 파일 수를 확인한다. 16~112프레임의 저속 접근, 135~276프레임의 돌진, 525프레임 앞뒤의 안장 분리와 639프레임의 말 이탈을 실제 화면에서 비교한다. 기승자·상대의 팔과 안장 관통, 미끄러지는 발굽, 순간이동, 피격 반응 누락은 자동 수치가 통과해도 반려한다. UE 빌드와 실화면 검수는 이 독립 사본에서 수행하지 않았다.

### A 통합 검사

첫 Windows 개발 빌드에서 RideView의 Team 지역 이름이 팀 배우 멤버를 가렸다. 카메라 대상 선택을 공용 검사 함수로 옮겨 MSVC C4458을 없애고 721프레임 전후 대상의 주소를 순서대로 검증한다.
