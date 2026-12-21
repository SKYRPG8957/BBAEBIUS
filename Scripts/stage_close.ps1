# Stage the arena source in a separate folder. The base includes the local
# 21-clip motion bank, mounted combat and GPU audience preparation.
param(
    [string]$Base='Saved/ReinSnapshot',
    [string]$Reader='Saved/B1-cc6606df',
    [string]$Recordings='../../빼르세르크',
    [switch]$Portrait,
    [switch]$Steel,
    [switch]$Forum,
    [switch]$Rim,
    [switch]$Reach,
    [switch]$Palm,
    [switch]$Pace,
    [switch]$Loom,
    [switch]$Stance,
    [switch]$Captions,
    [string]$SupportSource='Saved/B2-7e4ca8c',
    [string]$CaptionSource='Saved/A1-00dc9c8',
    [string]$Partner='Saved/PartnerGaze7'
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    $stage=Join-Path "$root/Saved" ('CloseStage-'+(Get-Date -Format yyyyMMdd-HHmmss))
    New-Item -Path "$stage/Gate" -ItemType Directory|Out-Null
    Copy-Item -LiteralPath "$Base/Source" -Destination "$stage/Gate" -Recurse
    function Invoke-ArenaScript([string]$File,[string[]]$Arguments) {
        & python -B -X utf8 "$PSScriptRoot/$File" @Arguments
        if($LASTEXITCODE){throw "$File failed"}
    }
    Invoke-ArenaScript 'rival_patch.py' @("$stage/Gate",$Reader)
    foreach($item in 'view_patch.py','embodied_patch.py','entry_patch.py'){
        Invoke-ArenaScript $item @("$stage/Gate")
    }
    Invoke-ArenaScript 'close_patch.py' @("$stage/Gate","$stage/Close")
    Invoke-ArenaScript 'footwork_patch.py' @("$stage/Close","$stage/Footwork")
    $out="$stage/Footwork"
    if($Captions){$Stance=$true}
    if($Stance){$Loom=$true}
    if($Loom){$Pace=$true}
    if($Pace){$Palm=$true}
    if($Palm){$Reach=$true}
    if($Reach){$Rim=$true}
    if($Rim){$Forum=$true}
    if($Forum){$Steel=$true}
    if($Portrait -or $Steel){
        Invoke-ArenaScript 'pose_order.py' @($out,"$stage/Order")
        Invoke-ArenaScript 'skin_patch.py' @("$stage/Order","$stage/Portrait")
        $out="$stage/Portrait"
    }
    Invoke-ArenaScript 'foley_bank.py' @($Recordings,"$out/Close.fol")
    if($Steel){
        Invoke-ArenaScript 'guard_patch.py' @($out,"$stage/Guard")
        Invoke-ArenaScript 'gaze_patch.py' @("$stage/Guard","$stage/Gaze")
        Invoke-ArenaScript 'bind_patch.py' @("$stage/Gaze","$stage/Steel")
        Invoke-ArenaScript 'steel_bank.py' @("$out/Close.fol","Saved/Steel","$stage/Steel/Close.fol")
        $out="$stage/Steel"
    }
    if($Forum){
        Invoke-ArenaScript 'union_patch.py' @($out,$Partner,"$stage/Joined")
        Invoke-ArenaScript 'stands_patch.py' @("$stage/Joined",$Partner,"$stage/Mixer")
        Invoke-ArenaScript 'warm_patch.py' @("$stage/Mixer",$Partner,"$stage/Loading")
        Invoke-ArenaScript 'arm_carry.py' @("$stage/Loading","$stage/Carry")
        Invoke-ArenaScript 'optical_patch.py' @("$stage/Carry","$stage/Forum","$Recordings/work/portraits/scans/v24")
        Copy-Item "$out/Close.fol" "$stage/Forum/Close.fol"
        Copy-Item "$Partner/Stands.bin" "$stage/Forum/Stands.fol"
        $out="$stage/Forum"
    }
    if($Rim){
        Invoke-ArenaScript 'rim_patch.py' @($out,"$stage/Rim")
        Copy-Item "$out/Close.fol" "$stage/Rim/Close.fol"
        Copy-Item "$out/Stands.fol" "$stage/Rim/Stands.fol"
        $out="$stage/Rim"
    }
    if($Reach){
        Invoke-ArenaScript 'hand_patch.py' @($out,"$stage/Hand")
        Invoke-ArenaScript 'rebound_patch.py' @("$stage/Hand","$stage/Reach")
        Copy-Item "$out/Close.fol" "$stage/Reach/Close.fol"
        Copy-Item "$out/Stands.fol" "$stage/Reach/Stands.fol"
        $out="$stage/Reach"
    }
    if($Palm){
        Invoke-ArenaScript 'palm_patch.py' @($out,"$stage/Palm")
        Copy-Item "$out/Close.fol" "$stage/Palm/Close.fol"
        Copy-Item "$out/Stands.fol" "$stage/Palm/Stands.fol"
        $out="$stage/Palm"
    }
    if($Pace){
        Invoke-ArenaScript 'riposte_patch.py' @($out,"$stage/Reply")
        Invoke-ArenaScript 'cost_patch.py' @("$stage/Reply","$stage/Pace")
        Copy-Item "$out/Close.fol" "$stage/Pace/Close.fol"
        Copy-Item "$out/Stands.fol" "$stage/Pace/Stands.fol"
        $out="$stage/Pace"
    }
    if($Loom){
        $bank=$out
        Invoke-ArenaScript 'cloth_patch.py' @($out,"$stage/Loom")
        $out="$stage/Loom"
        if($Stance){
            Invoke-ArenaScript 'support_patch.py' @($out,"$stage/Stance",$SupportSource)
            $out="$stage/Stance"
        }
        if($Captions){
            Invoke-ArenaScript 'captions_patch.py' @($out,"$stage/Caption",$CaptionSource)
            $out="$stage/Caption"
        }
        Copy-Item "$bank/Close.fol" "$out/Close.fol"
        Copy-Item "$bank/Stands.fol" "$out/Stands.fol"
    }
    Write-Output $out
}finally{Pop-Location}
