# systemd.bbclass only enables the system service, not the user-session units.
pkg_postinst_ontarget:${PN}[doc] = "Enable the PipeWire service for all users."
pkg_postinst_ontarget:${PN}() {
    systemctl --global enable pipewire.service
}

pkg_postinst_ontarget:pipewire-pulse[doc] = "Enable the PipeWire PulseAudio service for all users."

# The hyphen belongs to the package name, not a task name.
# nooelint: oelint.task.dash
pkg_postinst_ontarget:pipewire-pulse() {
    systemctl --global enable pipewire-pulse.service
}
