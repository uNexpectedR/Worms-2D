{
  description = "worms_core: Basecamp core (src/worms.cpp, worms_host.cpp, worms_core_impl.cpp). nix build '.#lgx-portable'";

  inputs = {
    # Basecamp 0.3.x: builder 0.3.1 (release tag), same pin as gamekit games.
    logos-module-builder.url = "github:logos-co/logos-module-builder/0.3.1";
  };

  outputs = inputs@{ logos-module-builder, ... }:
    logos-module-builder.lib.mkLogosModule {
      src = ./.;
      configFile = ./metadata.json;
      flakeInputs = inputs;
    };
}
