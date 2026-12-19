# A · 결말 자막

패배와 우승 두 장면의 호칭도 배비우스로 통일했다. 대사 타이밍과 원본 녹음은 유지한다. Tests/noon_a_final_name.py로 두 자막을 확인한다.

## CP06 이후 검사 정정

C의 #1 보고를 Windows에서 재현했다. CP06의 StoryEpilogue.h는 이미 두 장면 모두 배비우스를 부르지만 Tests/noon_e08.cpp의 38행이 옛 호칭을 기대해 중단됐다. 두 문장의 구두점과 나머지 대사는 그대로 검사한다. Python 검사에서도 런타임과 E08의 두 문장이 각각 일치해야 한다.

Windows에서 C++17로 E08의 재생·건너뛰기·이어하기 24개 경로와 Tests/noon_a_final_name.py, Tests/noon_a_hero_name.py, Tests/noon_a_book_name.py가 통과했다. 이 수정은 테스트 전용이며 실행 파일이나 원본 음성을 변경하지 않는다.
