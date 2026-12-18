# 관중석 배역 적용

갤러리 생성 시 옷감 부분에만 색을 분류한다. 같은 좌석의 다른 LOD에도 동일한 좌석 배역과 체형을 사용한다. 프레임마다 인스턴스를 다시 추가하지 않는다.

`Tests/noon_a_gallery_ue.py`와 `Tests/noon_a_gallery_cast.cpp`로 연결 순서와 얼굴 UV, 배색, 좌석 분포를 확인한다. `-ArenaStandEncore`에서 통로와 사람의 경계를 본다. 원본 여섯 얼굴의 한계는 남아 있다.
