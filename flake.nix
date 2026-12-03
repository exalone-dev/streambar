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
	};
}
		
