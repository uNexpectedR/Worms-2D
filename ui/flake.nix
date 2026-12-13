{
  description = "worms ui_qml (qml/Main.qml, qml/GameShell.qml) over worms_core. nix build '.#lgx-portable'";

  inputs = {
    logos-module-builder.url = "github:logos-co/logos-module-builder/0.3.1";
    worms_core.url = "path:../core";
    worms_core.inputs.logos-module-builder.follows = "logos-module-builder";
  };

  outputs = inputs@{ logos-module-builder, ... }:
    logos-module-builder.lib.mkLogosQmlModule {
      src = ./.;
      configFile = ./metadata.json;
      flakeInputs = inputs;
    };
}
