using System;
using System.Collections.Generic;
using System.Management;
using System.Threading.Tasks;

namespace Bbaebius {
    // A local first-launch hint, never an override of an explicit user choice.
    internal static class Adapters {
        internal static bool IntelOnly(IEnumerable<string> names) {
            bool integrated=false;
            foreach(string adapter in names) {
                string name=(adapter??"").ToUpperInvariant().Replace("(R)","").Replace("(TM)","");
                if(name.Contains("NVIDIA")||name.Contains("AMD")||name.Contains("RADEON"))return false;
                if(!name.Contains("INTEL"))continue;
                // Arc A/B-series and Iris Xe MAX can be separate adapters.
                if(name.Contains("XE MAX") || name.Contains("ARC A") || name.Contains("ARC B"))return false;
                if(name.Contains("HD GRAPHICS") || name.Contains("IRIS") ||
                   name.Equals("INTEL GRAPHICS") || name.Contains("ARC 1") ||
                   name.Contains("ARC GRAPHICS"))integrated=true;
            }
            return integrated;
        }
        static bool Detect() {
            try {
                var names=new List<string>();
                using(var query=new ManagementObjectSearcher(
                    "SELECT Name,ConfigManagerErrorCode FROM Win32_VideoController")) {
                    query.Options.Timeout=TimeSpan.FromMilliseconds(700);
                    using(var devices=query.Get()) {
                        foreach(ManagementObject device in devices)using(device) {
                            if(Convert.ToInt32(device["ConfigManagerErrorCode"])==0)
                                names.Add(Convert.ToString(device["Name"]));
                        }
                    }
                }
                return IntelOnly(names);
            } catch(ManagementException) { return false; }
              catch(System.Runtime.InteropServices.COMException) { return false; }
              catch(UnauthorizedAccessException) { return false; }
        }
        internal static bool PreferLite() {
            // WMI can be disabled or slow on school PCs. Do not stall launch.
            try {
                var task=Task.Run((Func<bool>)Detect);
                return task.Wait(850)&&task.Result;
            } catch(AggregateException) { return false; }
        }
    }
}
