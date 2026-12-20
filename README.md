# pysysdc ![Github Actions Status](https://github.com/sb0y/pysysdc/actions/workflows/python-publish.yml/badge.svg)


An sd-bus adapter for Python 3.5+ that lets you manage services, publish and call D-Bus methods, and control systemd units natively.

Tested on Ubuntu 16.04, Ubuntu 20.04 and Ubuntu 24.04.

Prebuilt wheels on PyPI require glibc 2.24 or newer and a recent `pip`. On older systems, such as Ubuntu 16.04, `pip` builds the package from source (see [How to compile](#how-to-compile)), or you can install the DEB package (see [How to build DEB package](#how-to-build-deb-package)).

## Idea
If you orchestrate a large number of services on a Linux system, you have to run `service` or `systemctl` quite often.
To do this programmatically, in most cases you have to spawn a process through a shell (to parse the `systemctl` arguments), which may force you to escape special characters in the arguments.

What does the `systemctl restart nginx.service` command actually do? It sends a message over D-Bus to the systemd daemon (PID 1), which restarts the `nginx` service.
What if you could send that message to systemd over D-Bus directly from Python? And what if the same mechanism could be used for IPC?

## How to compile
```
sudo apt update
sudo apt install python3-setuptools python3-stdeb python3-all-dev libsystemd-dev dh-python
python3 ./setup.py build
```

## How to build DEB package
Run `build.sh`. Make sure the `fakeroot` package is installed.
```
sudo apt update
sudo apt install fakeroot python3-setuptools python3-stdeb python3-all-dev libsystemd-dev
./build.sh
```

## How to use
For example, you can reload the `nginx` service like this:
```python
import pysysdc.systemctl as systemctl

systemctl(svc="nginx", action="reload")
```

All supported actions are listed [here](https://github.com/sb0y/pysysdc/blob/main/pysysdc/systemctl.py#L8).

You can also set the hostname without spawning a subprocess, editing configuration files, etc.:
```python
from pysysdc.methods import Methods

Methods.set_pretty_hostname("myhostname")
```
Or reboot the machine:
```python
from pysysdc.methods import Methods

Methods.machine_reboot()
```
See the other implemented systemd methods [here](https://github.com/sb0y/pysysdc/blob/main/pysysdc/methods.py).

You can also publish a method in your own service:
```python
from pysysdc.sdbus import SDServer

token_data = "Zm9yaDhhOWViZWJjMjYxZmU1MTVlOTlhNjczMWE3NWQ3N2ZiOjoyMDQ3NzY6Omh0dHA6Ly9yZWdpb25zZWZmZWN0aXZlLmNvbS86Ojo6MTUxMDczMjE6OjY2NDcxNDo6MDo6MTo6MTo6OjowOjpkZWZhdWx0Ojow"
def token(arg: str) -> tuple:
	print("Hello from handler token().")
	print("Function called with argument: '%s'." % arg)
	return True, token_data

def config(mode: str, data: str) -> tuple:
	print("Hello from handler config().")
	print("Mode: '%s'" % mode)
	print("Data: '%s'" % data)
	return True, 'done', 'test', 10

sd = SDServer(
	(
		{"path": "/dc/cloud/auth", 
		"if_name": "dc.cloud.auth", 
		"method_name": "Token", 
		"input_sig": "s", 
		"output_sig": "is", 
		"method_handler": token},

		{"path": "/dc/cloud/auth",
		"if_name": "dc.cloud.auth.config", 
		"method_name": "Config", 
		"input_sig": "ss", 
		"output_sig": "issi", 
		"method_handler": config},
	)

)
sd.listen() # blocking
```

and call it from another program:

```python
from pysysdc.sdbus import SDClient

sd = SDClient(
	service_name="dc.cloud.auth",
	path="/dc/cloud/auth",
	if_name="dc.cloud.auth",
	method_name="Token",
	input_sig="s",
	output_sig="is"
)
ret = sd.send(method_name="Token", first_arg="get")
print(ret)
print(repr(ret))
```
