# Array renderers
function ToCArray($name,$buf){
  $lines = "static unsigned char $name[] = {"
  for($i=0;$i -lt $buf.Length;$i++){
    if($i % 12 -eq 0){ $lines += "`n  " }
    $lines += "0x{0:X2}" -f $buf[$i]
    if($i -lt $buf.Length-1){ $lines += ", " }
  }
  $lines += "`n};`n"
  return $lines
}

function ToAsmDb($lbl,$buf){
  $lines = "$lbl:`n"
  for($i=0;$i -lt $buf.Length;$i++){
    $lines += "    db 0x{0:X2}" -f $buf[$i]
    if($i -lt $buf.Length-1){ $lines += ", " }
    if(($i+1)%8 -eq 0){ $lines += "`n" }
  }
  $lines += "`n"
  return $lines
}

function ToCppVec($name,$buf){
  $lines = "std::vector<uint8_t> $name = {"
  for($i=0;$i -lt $buf.Length;$i++){
    if($i % 12 -eq 0){ $lines += "`n  " }
    $lines += "0x{0:X2}" -f $buf[$i]
    if($i -lt $buf.Length-1){ $lines += ", " }
  }
  $lines += "`n};`n"
  return $lines
}

function ToJavaArr($name,$buf){
  $lines = "byte[] $name = new byte[]{"
  for($i=0;$i -lt $buf.Length;$i++){
    if($i % 12 -eq 0){ $lines += "`n  " }
    $lines += "(byte)0x{0:X2}" -f $buf[$i]
    if($i -lt $buf.Length-1){ $lines += ", " }
  }
  $lines += "`n};`n"
  return $lines
}