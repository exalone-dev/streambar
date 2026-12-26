{
    description = "Wayland status bar";

    inputs.nixpkgs.url = "github:NixOs/nixpkgs/nixos-unstable";

    outputs = { self, nixpkgs }:
	let
	    system = "x86_64-linux";
	    pkgs = nixpkgs.legacyPackages.${system};
	in {
	    devShells.${system}.default = pkgs.mkShell {
		nativeBuildInputs = with pkgs; [
		    meson
		    ninja
		    gdb
		    pkg-config
		    wayland
		    cairo
		    pango
		    wayland-scanner
		    wayland-protocols
		];
	    };
	    packages.${system}.default = pkgs.stdenv.mkDerivation {
		pname = "streambar";
		version = "0.1.0";
		meta = {
			description = "Wayland status bar";
			license = pkgs.lib.licenses.gpl3Plus;
			platforms = [ "x86_64-linux" ];
		};
		src = self;
		nativeBuildInputs = with pkgs; [
		    meson
		    ninja
		    pkg-config
		    wayland-scanner
		    python3
		];
		buildInputs = with pkgs; [
		    wayland
		    cairo
		    pango
		    wayland-protocols
		];
	    };
	};
}
		
