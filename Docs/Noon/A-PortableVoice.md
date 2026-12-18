# CP04 실행본 검수

UE 5.9 Windows Shipping은 -ArenaPortableCheck에서 원고, 글꼴, 영화, 근접 효과음, 관중, 악기와 대사 로딩까지 확인한다. 깨끗하게 압축을 푼 실행본의 PortableCheck.txt를 첫 인자로 전달할 수 있다. 로딩 검사는 장면별 재생과 화질을 보증하지 않는다. 승리 직후 남은 전투 상태창을 숨기고 첫 무기고 입력 전까지 장비를 유지한다. C12a와 D12를 통합했다. 무기 파손은 실기 장면에서 관측했지만 방패의 파손 빈도는 추가 검수 대상이다.

검증 명령은 다음과 같다.

    python -B Tests/noon_a_portable_voice.py
