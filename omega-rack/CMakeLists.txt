# Omega Rack: eight slots of Omega instruments patched together, with a mixer. Not an instrument
# itself: it links the four -instrument libraries (docs/rack/design.md).
omega_add_plugin(omega-rack
    PRODUCT_NAME "Omega Rack"   PLUGIN_CODE Orck
    CLAP_ID "com.transwarp.omega-rack"   CLAP_FEATURES instrument synthesizer stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE)

target_link_libraries(omega-rack PRIVATE
    omega-dfam-instrument
    omega-mother32-instrument
    omega-subharmonicon-instrument
    omega-labyrinth-instrument)
