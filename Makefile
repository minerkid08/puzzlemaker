clean:
	@rm -r $(build)

release:
	@mkdir -p build/linux
	@mkdir -p build/windows
	@docker run -t -v ../:/data puzzlemaker-build
	@make -f build.mk --no-print-directory windows build=build/windows
	@make -f release.mk --no-print-directory

container:
	@docker build -t puzzlemaker-build .
