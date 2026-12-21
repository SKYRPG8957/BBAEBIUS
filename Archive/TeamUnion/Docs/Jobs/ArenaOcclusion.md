# K2 · 층과 아치에 가려진 좌석 선별

Gallery.inl의 Build에서 고정 순서로 최대 110개 Block을 보관한다. `ellipse(rx, ry, angle, halfAngle, depth, bottom, top, padding)`은 해당 열 중심 반경 두 개, 구역 중심각과 반각(rad), 반깊이·최저·최고 높이와 여유(m)에서 보수적인 월드 축 경계 상자를 만든다. 0번은 2π를 넘어가도 분리하지 않는다. 실제 팔 동작과 돌출 소품만큼 padding을 준다.

ArenaMode.cpp에서 최종 카메라의 월드 위치(m), 정면과 위, 수직 시야각(rad), 가로/세로 비율, 원거리 평면을 `select(camera, blocks, count, faces, faceCount)`에 넘긴다. Forum.inl의 실제로 채워진 단이나 기둥 면만 Facade로 넣는다. 폭·높이는 절반값, 중앙 개구부는 반폭과 바닥부터의 전체 높이다. 아치의 빈 부분을 완전히 감싸도록 개구부를 넓힌다. 손상된 벽은 제외한다. 상자 꼭짓점 투영 전체가 단일 불투명 면 안에 있고 개구부와 떨어진 경우만 가린다.

level은 Hidden, Far, Medium, Close다. 6 m 안은 유지하고 단계 전환에 서로 다른 진입·이탈 거리를 쓴다. 블록 순서 변경과 카메라 컷에는 reset한다. 22개 기존 메시를 층별로 분리하기 전에는 같은 구역 중 가장 가까운 단계로 합친다. 중앙·벽·근접·화면비·개구부 일부 노출·경계·거리 떨림 및 240시점 선별 비용을 검사했다. 테스트에서 면 검사 수와 시간을 출력하며 GPU 비용과 실제 메시 가림은 통합 후 확인한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/arena_occlusion.cpp -o Saved/arena_occlusion`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
