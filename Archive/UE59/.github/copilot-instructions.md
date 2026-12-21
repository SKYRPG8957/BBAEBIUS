BBAEBIUS는 Unreal Engine 5.9 전용 PC 3인칭 액션 RPG다. UE C++, 블루프린트, 네이티브 에셋으로 개발한다.
HTML, WebGL, WebAssembly, 웹 게임·브라우저 시제품을 생성·변경·빌드·배포하지 않는다. Preview/, Play/, Scripts/web.sh는 작업 대상에서 제외한다.
배민우가 콜로세움 안에서 WASD로 자유롭게 이동하고 마우스로 시점을 돌린다. NPC와의 1대1 결투에서 승리하면 장비를 선택해 성장한다.
변경 전 AGENTS.md, README.md, GAME_DESIGN.md, Docs/REALISM.md를 읽는다. 에디터가 없다면 UE 프로젝트 코드를 작업하고 독립 C++ 검사와 UE 실행 검증을 구분한다.

팀 작업을 맡으라는 요청을 받으면 AGENTS.md의 팀 배정 절차와 Docs/TEAM.md를 따라 예약을 확인하고 배정된 일부터 구현한다. 네 명이 각자 두 세션을 사용한다. 온라인에서는 team/queue의 실제 작업표를 우선한다. 연속 작업을 요청받으면 active만 재개하고 제출한 즉시 python Scripts/Claim.py next로 새 브랜치를 받아 계속한다. review와 done을 반복하지 않는다.
작업 폴더, 에셋, Binaries, Intermediate, Saved를 다른 세션과 공유하지 않는다. 원본과 다른 세션의 파일을 자동 병합하거나 덮어쓰지 않는다.
비공개 개발 자료, 변환된 모델과 미디어, 개인 도구 경로 및 엔진 플러그인은 공개 Git에 추가하지 않는다.
