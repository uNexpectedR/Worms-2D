{
  description = "worms_core: Basecamp core (src/worms.cpp, worms_host.cpp, worms_core_impl.cpp). nix build '.#lgx-portable'";

  inputs = {
    # Basecamp 0.3.x: builder 0.3.1 (release tag), same pin as gamekit games.
    logos-module-builder.url = "github:logos-co/logos-module-builder/0.3.1";
    # Same pins as skyway_core: Delivery 0.4+ (fleet keys + RLN registry). rln_module
    # is optional at load; DeliveryNode uses it when the host has it.
    delivery_module.url = "github:logos-co/logos-delivery-module/v0.4.0";
    rln_module.follows = "delivery_module/rln_module";
  };

  outputs = inputs@{ logos-module-builder, ... }:
    logos-module-builder.lib.mkLogosModule {
      src = ./.;
      configFile = ./metadata.json;
      flakeInputs = inputs;
    };
}
