{ lib, stdenv, cmake, pkg-config, gtk3, wrapGAppsHook3, makeWrapper, uxplay }:
stdenv.mkDerivation {
  pname = "my-mirror";
  version = lib.removeSuffix "\n" (builtins.readFile ../VERSION);
  src = ../.;
  cmakeDir = "../linux";
  nativeBuildInputs = [ cmake pkg-config wrapGAppsHook3 makeWrapper ];
  buildInputs = [ gtk3 ];
  cmakeFlags = [ "-DBUILD_TESTING=OFF" ];
  preFixup = ''
    gappsWrapperArgs+=(--prefix PATH : ${lib.makeBinPath [ uxplay ]})
  '';
  meta = {
    description = "Récepteur AirPlay My Mirror natif C++/GTK";
    license = lib.licenses.mit;
    platforms = lib.platforms.linux;
    mainProgram = "my-mirror";
  };
}
