from typing import Union
import logging
import pysysdc

class SDReply(object):
	"""
	Wraps a reply tuple from the C layer. Two shapes are possible:
	  * send():         (sd_code: int, py_code: int, py_string: str, ...) or (sd_code,) on bus error
	  * unit_control(): (ok: bool, job_path: str | None)
	"""
	sd_code = -1
	py_code = -1
	py_string = None
	# kept for backward compatibility, never filled
	py_int = None
	py_bool = None
	strerr = ''
	def __init__(self, init_tuple: tuple, strerr: str = None) -> None:
		"""strerr: error text already read by the caller (get_last_error() clears it, a second read is empty)"""
		tuple_len = len(init_tuple)
		if tuple_len > 0:
			self.sd_code = init_tuple[0]
			if not isinstance(self.sd_code, bool) and self.sd_code < 0:
				if strerr is None:
					strerr = pysysdc.get_last_error(self.sd_code)
					logging.error("SDReply: '%s'", strerr)
				self.strerr = strerr
		if tuple_len > 1:
			if isinstance(init_tuple[1], int):
				self.py_code = init_tuple[1]
			elif isinstance(init_tuple[1], str):
				self.py_string = init_tuple[1]
		if tuple_len > 2 and init_tuple[2] is not None:
			self.py_string = init_tuple[2]

	def __bool__(self) -> bool:
		# unit_control(): first element is the success flag itself
		if isinstance(self.sd_code, bool):
			return self.sd_code
		# send(): the bus call must succeed and the handler must return a positive code;
		# dc services return True/False as the code, and their clients check `py_code > 0`
		return self.sd_code >= 0 and self.py_code > 0

	def __repr__(self) -> str:
		return 'SDReply({"sd_code": %s, "py_code": "%s", "py_string": "%s"})' % (str(self.sd_code), str(self.py_code), str(self.py_string))

	def __getitem__(self, index: int) -> Union[str, int, bool]:
		# this order is for backwards compatibility
		lst = [self.sd_code, self.py_string, self.py_code]
		return lst[index]

	def __str__(self) -> str:
		if self.py_string is not None:
			return self.py_string
		return str(self.py_code)

	def __int__(self) -> int:
		return int(self.py_code)

	def __del__(self) -> None:
		pass

	def to_string(self) -> str:
		return self.__str__()

	def to_int(self) -> int:
		return self.__int__()

	def to_bool(self) -> bool:
		return self.__bool__()
