package main

import "C"
import (
	"fmt"
	"os"
)

//export GoInit
func GoInit() {
	logFile, err := os.Create("ro-ui-go-init.log")
	if err == nil {
		logFile.WriteString("[ro-ui] GoInit() called from C wrapper\n")
		logFile.WriteString("[ro-ui] Go code is running!\n")
		logFile.Close()
	}

	fmt.Println("=====================================")
	fmt.Println("  ro-ui - Ragnarok Online UI Mod")
	fmt.Println("=====================================")
	fmt.Println()
	fmt.Println("[ro-ui] Initialized via C wrapper + Go")
	fmt.Println("[ro-ui] Ready for development!")
}

func main() {}
