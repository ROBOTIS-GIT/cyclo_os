# Add the NVIDIA runtime to the shared Docker configuration only on Tegra.
do_install[postfuncs] += "${@'cyclo_docker_nvidia_runtime' if 'tegra' in d.getVar('OVERRIDES').split(':') else ''}"

cyclo_docker_nvidia_runtime[doc] = "Register the NVIDIA runtime in the Docker configuration."
python cyclo_docker_nvidia_runtime() {
    import json
    import os

    config_path = os.path.join(d.getVar("D"), d.getVar("sysconfdir").lstrip("/"), "docker", "daemon.json")
    with open(config_path) as config_file:
        config = json.load(config_file)
    config.setdefault("runtimes", {})["nvidia"] = {
        "path": "nvidia-container-runtime",
        "runtimeArgs": [],
    }
    with open(config_path, "w") as config_file:
        json.dump(config, config_file, indent=2)
        config_file.write("\n")
}
