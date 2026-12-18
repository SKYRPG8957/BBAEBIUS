# 관중석 중간층과 상층의 배역과 옷감

CP04 Stand2의 0500, 0538, 0700, 0721에서 반복되는 같은 얼굴과 같은 옷의 줄을 줄인다. 플레이어와 상대의 외형, 경기, 관중의 감정과 동작, 앞줄 전용 관객에는 영향을 주지 않는다.

## 통합 담당자용 연결

`GalleryActors.inl`의 `#include "Audience.h"` 다음에 `#include "GalleryCast.h"`를 추가한다. `Describe`의 정점 루프 앞에 `const Sand::GalleryCast::Dye ClothDye(Body);`를 두고 `const auto V=Body.vertex(I);` 한 줄을 `const auto V=ClothDye.vertex(Body,I);`로 교체한다.

`Build`의 `Dice D;` 앞에 `Sand::GalleryCast CastPlan;`을 한 번 선언한다. 기존 `Group`을 고르는 줄만 다음으로 바꾼다.

```cpp
auto* Group=Groups[CastPlan.next(Band,Sector,Row,Seat,D.roll())];
```

기존 `Size`와 `SetCustomDataValue`는 유지하고 `AddInstance` 한 줄을 교체한다.

```cpp
const auto Fit=Sand::GalleryCast::shape(Band,Sector,Row,Seat,float(Size));
int Id=Group->AddInstance(FTransform(Face,Origin,FVector(Fit.x,Fit.y,Fit.z)));
```

## 판단과 회귀

* 기존 BCW2의 연결된 의복 껍질만 재분류한다. 얼굴 UV가 있거나 재질 지정이 끝난 껍질은 보존한다. 기존 M_Audience의 관객별 염색과 직물 분기를 쓴다. 맨틀은 배색을 보존한다. 인덱스, 위치, 노멀, UV, 애니메이션 텍스처와 관객수는 그대로다. 같은 섹터에서 가장 최근 두 사람과 이전 줄 ±1열의 얼굴을 피한다. 여섯 명 중 한 명 이상은 항상 남는다.
* 분류는 로딩 중 18개 메시당 한 번, 배역과 체형은 인스턴스 추가 전 한 번이다. 새 렌더 컴포넌트나 매 프레임 갱신은 없다. 파일을 변경하거나 배포하지 않는다.
* `zig c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/noon_a_gallery_cast.cpp -o gallery.exe` 후 `gallery.exe` 또는 비공개 원본이 있는 환경에서 `gallery.exe Content/Field/Crowd.bin`. CP04 로컬 원본에서 39,589석 유지, 같은 섹터 한 줄의 연속 중복 6,382→0, 18개 메시 6,235개 옷 정점 분류와 얼굴 정점 2,482개 원본 보존을 확인했다. 갱신된 원본에는 옷 영역과 피부 경계가 맞는지 다시 확인한다.
* UE 재촬영은 통합 담당자가 맡는다. -ArenaStandCheck 0500, 0538, 0700, 0721, 2448과 멀어질 때 두 LOD 경계를 비교한다. 피부가 옷색으로 변하거나, 맨틀이 번쩍이거나, 동작 중 색이 바뀌거나, 통로를 침범하면 반려한다. 기존 6배역과 재질을 쓰므로 먼 자리까지 모두 다른 얼굴은 아니다.
