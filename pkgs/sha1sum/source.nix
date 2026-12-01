{
  runCommand,
  source,
  revision,
}:
runCommand "sha1sum.c"
  {
    outputHash = "sha256-LIcy0GXxvp5cUoZsfZAwGvk0C+G05HmJSP/FRgupAHM=";
    outputHashMode = "flat";
    passthru = { inherit revision; };
  }
  ''
    cp ${source}/sys/src/cmd/sha1sum.c "$out"
  ''
