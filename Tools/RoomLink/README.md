# 인터넷 사설 대전

[플레이 방법](../../Docs/Multiplayer/Play.md) · [판정](../../Docs/Multiplayer/Battle.md) · [스냅숏](../../Docs/Multiplayer/Snapshot.md)

Windows 64비트에서 Go 1.27.5를 준비하고 저장소 루트에서 `pwsh -File Tools/RoomLink/Build.ps1`을 실행한다. 모듈과 라이선스 목록을 확인하고 테스트한 뒤 `Binaries/Win64/RoomLink.exe`를 만든다. 업그레이드로 의존성이 달라지면 `-RefreshNotices` 결과를 검토한다. 패키징할 때 게임 본체와 같은 폴더에 실행 파일과 `RoomLink-NOTICES.txt`를 둔다.

## 연결 과정

1. 인터넷 방을 만들거나 번호로 들어갈 때 UE가 RoomLink를 시작한다. 메뉴로 나가면 종료한다. 같은 네트워크 탭에서는 기존 UE 소켓을 사용한다.
2. `stun.cloudflare.com:3478`에서 외부 UDP 주소를 확인한다. [주소록](https://bbaebius-rooms-53.workspace-937661.chatgpt.site)에서 짧은 시간 동안 만남에 필요한 값을 교환한다. 방장이 주소록을 갱신한다. 갱신이 끊기면 약 35초 후 방이 만료된다.
3. 여섯 자리로 조회 키와 주소 봉투의 키를 유도한다. 게임 닉네임과 전투 입력은 주소록으로 보내지 않는다. 주소록과 STUN 서버는 접속자 IP를 볼 수 있다. 숫자 조합은 백만 개뿐이다. 번호를 강한 비밀로 여기거나 공개하지 않는다.
4. 방장과 참가자가 UDP로 직접 연결을 시도한다. QUIC 스트림으로 게임 데이터를 주고받는다. 방장 PC의 UE가 모든 전투를 판정한다. TURN과 다른 패킷 중계는 사용하지 않는다. 방화벽과 주소 변환 방식에 따라 연결되지 않을 수 있다.

## 검증

- `go test ./...`에서 임시 주소록과 루프백으로 방 생명주기, 잘못된 코드, 여러 참가자와 동시 스트림을 확인한다. 동작 중인 공개 방에는 테스트 트래픽을 보내지 않는다.
- Windows Development의 `-ArenaRoomTest=Direct`는 한 컴퓨터에서 두 편을 실행한다. `-RoomOnlineQA`를 더하면 실제 주소록과 STUN도 사용한다. 이 결과로 서로 다른 가정의 공유기 호환성을 판단할 수 없다.
- 테스트로 만든 초대 번호, 로그, 플레이어 자료, 로컬 설정은 공개 브랜치에 올리지 않는다.
