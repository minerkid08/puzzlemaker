clean:
	@rm -r $(build)

release:
	@build puzzlemaker
	@make -f build.mk --no-print-directory build=build/windows
	@make -f release.mk --no-print-directory

-include $(dFiles) $(luaDFiles) $(gladDFiles) $(cjsonDFiles) $(libDFiles)
