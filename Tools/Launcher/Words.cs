using System;
using System.Globalization;
using System.IO;
using System.Collections.Generic;
using System.Windows.Markup;
using System.Xml;

namespace Bbaebius {
    // Display language and number formatting are independent. Only replace
    // authored UI strings, never error details, paths, manifest or game data.
    internal static class Words {
        internal static bool English {
            get { return !String.Equals(CultureInfo.CurrentUICulture.TwoLetterISOLanguageName, "ko", StringComparison.OrdinalIgnoreCase); }
        }
        internal static string Text(string korean,string english) { return English?english:korean; }
        internal static object Layout(Stream resource) {
            if (!English) return XamlReader.Load(resource);
            var labels=new Dictionary<string,string>(StringComparer.Ordinal) {
                {"배 비 우 스 의   콜 로 세 움","T H E   C O L O S S E U M"},
                {"확인 중","Checking"},
                {"런처 설정","Settings"},
                {"실행 모드","Launch mode"},
                {"기본","Default"},
                {"최고 화질","Highest"},
                {"성능 우선","Fast"},
                {"호환 모드","Compat."},
                {"초저사양, 내장 그래픽, 720p, DirectX 11","Low spec, integrated graphics, 720p, DirectX 11"},
                {"30 FPS로 시작합니다. 게임 설정에서 내부 해상도와 프레임 제한을 바꿀 수 있습니다.","Starts at 30 FPS. Set render scale and frame limit in the game."},
                {"초저사양","Low spec"},
                {"내장 그래픽   ·   720p   ·   DX11","Integrated GPU   ·   720p   ·   DX11"},
                {"설치 위치","Install folder"},
                {"폴더 열기","Open folder"},
                {"위치 선택","Change"},
                {"업데이트 확인","Check for updates"},
                {"파일 검사 및 복구","Verify & repair"},
                {"ZIP 가져오기","Import ZIP"},
                {"이전 버전 실행","Previous build"},
                {"돌아가기","Back"},
                {"최소화","Minimise"},
                {"닫기","Close"},
            };
            var document=new XmlDocument { XmlResolver=null };
            using(var source=XmlReader.Create(resource,new XmlReaderSettings { DtdProcessing=DtdProcessing.Prohibit }))
                document.Load(source);
            foreach(XmlAttribute attribute in document.SelectNodes("//@*")) {
                string translation;
                if(labels.TryGetValue(attribute.Value,out translation))attribute.Value=translation;
            }
            using(var reader=new XmlNodeReader(document))return XamlReader.Load(reader);
        }
    }
}
