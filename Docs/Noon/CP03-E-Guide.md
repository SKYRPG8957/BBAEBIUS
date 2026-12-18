# CP03-E-GUIDE · 침대·출정 이동 키와 저장 범위 안내

[#40 숙소·출정](https://github.com/SKYRPG8957/BBAEBIUS/issues/40) · [숙박 시선 96163b5a6bcc](https://github.com/SKYRPG8957/BBAEBIUS/issues/40#issuecomment-7849942632) 위 후속. 먼저 숙박을 적용하고 이번 변경만 이어 받는다. [A의 가격 글자 수정](https://github.com/SKYRPG8957/BBAEBIUS/issues/26#issuecomment-7849995411)과 충돌하지 않도록 `ArmoryCaption.inl`은 변경하지 않았다.

## A의 표시 연결

현재 `ArmoryCaption.inl`에서 `Explore || Depart` 블록만 아래로 바꾸고 기존 `else if(Handover …)`부터 거래·가격·전환·암전은 보존한다. 기존 아래쪽 그라데이션 위 1440×810 안전 영역에서 목표, 동작, 저장 범위를 한 줄씩 그린다.

```cpp
if(Visit.stage==State::Explore){
    Visit.guide().draw([&](const wchar_t* words,int y,int size,bool active){
        Text(words,720,y,size,active?Gold:Paper);
    });
}else if(Visit.stage==State::Depart){
    Text(TEXT("경기장으로 출정합니다."),720,713,20,Paper);
}
```

팀의 `Visit.walk`와 `ArenaMode.cpp`의 실제 W/A/S/D 및 E 입력에 맞췄다. 보유 장비와 구매·수면을 읽고 안내만 한다. 시점·키·원장·프레임 상태를 바꾸지 않는다. 처음에는 원래 인사와 구매 없이 나갈 수 있다는 안내, 거래 후에는 침대, 휴식 후에는 문, 구매하지 않은 날에는 문으로 안내한다. 침대 앞과 출구 안에서는 이동 키 대신 E를 보여 준다. 물건을 산 후 먼저 문에 도달해도 출정키를 보여 주지 않는다. 월드 기준 문·침대 방향을 현재 시선에 맞는 8방향으로 변환하고 모서리에서 침구와 선반을 피하도록 통로를 거친다.

`Armorer::Save`와 `Visit::RestSave`는 시험용 메모리 구조다. CP03 소스에 실행을 종료한 뒤 전투·장비를 복원하는 파일 경로는 없다. 설정 저장과 구분해 “진행과 장비는 게임을 종료하거나 새로 시작하면 초기화됩니다.”를 표시한다. 실제 영구 저장이 연결될 때 문구도 함께 갱신한다. 새 파일 입출력과 외부 자산은 없다.

## 판정

유효한 92개 위치 × 32개 시선 × 구매 전·구매 후·휴식 후 3조건 × 10·30·60·120 Hz의 35,328개 경로에서 표시된 키만 입력해 목적지에 도착했다. 다음 행동을 한 번 누르기까지 최장 이동은 1.80초였다. 이동 중 잔액과 주문 번호 불변, 숙박·거래 중 경로 안내 숨김, 8방향 표시, 문 앞에서 눕기 안내와 출정 안내의 배타성을 확인했다. 위 호출을 끼운 별도 검사본에서도 `noon_e03c`와 `noon_e05a`가 통과했다. 실제 HUD 표시에는 A 호출이 필요하다.

UE 5.9 Development에서 [#41 키 재현](https://github.com/SKYRPG8957/BBAEBIUS/issues/41#issuecomment-7848906690)의 N823·895·915·1065·1110과 구매 없이 창구에서 도로 나온 경우, 수면 전 문 사용·눕기 취소, 일시정지와 재개를 본다. `-ArenaShopTest -UseFixedTimeStep -FPS=60`은 숙박까지 입력한 A의 갱신본을 쓴다. 기본·성능 우선 1920×1080·2520×1080 정속 및 ¼속으로 한글 잘림과 가격표·보상·암전 겹침을 확인한다. 유지 범위 안내가 새 경기 시작이나 옵션 저장 완료로 오해되지 않는지 점검한다.

## 재현과 검사 범위

```sh
mkdir -p Saved
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/cp03_e_guide.cpp -o Saved/test-cp03_e_guide
Saved/test-cp03_e_guide
```

Windows x64 Clang C++17에서 위 검사를 실행했다. 고정 CP03 원본의 구형 관중석 검사에서 `gallerySeatAngle`을 찾지 못한다. 별도 사본에 [A-CP4](https://github.com/SKYRPG8957/BBAEBIUS/commit/da957cffad55ae5abc9f70e9c8762a48f1e100f9737a91d34405becd583ed09b)의 `Tests/noon_a_cp4.cpp`와 `Tests/stand_silhouette.cpp` 두 파일만 대입하고 `bash Scripts/test.sh`로 C++ 127종, Python 5건 통과를 확인했다. 그 두 파일은 제출에 포함하지 않았다. UE 5.9 빌드·PIE·패키지 실기 검토 대기.
