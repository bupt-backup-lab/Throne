package process

import (
	"encoding/json"
	"fmt"
	"os"
	"os/exec"
	"strings"
	"sync"
	"time"

	"github.com/sagernet/sing/common/atomic"
)

const (
	extraCorePrefix = "Extra Core"
	stopWaitTimeout = 5 * time.Second
)

type Process struct {
	path        string
	args        []string
	noOut       bool
	cleanupPath string
	run         running
	done        chan struct{}
	stopped     atomic.Bool
	cleanupOnce sync.Once
}

type running interface {
	Wait() error
	Kill() error
}

func NewProcess(path string, args []string, noOut bool) *Process {
	return &Process{path: path, args: args, noOut: noOut}
}

// The path is removed recursively when the process stops, exits, or fails to start; "" means nothing to clean up.
func (p *Process) SetCleanupPath(path string) {
	p.cleanupPath = path
}

func (p *Process) Start() error {
	run, err := startChild(p.path, p.args, p.noOut)
	if err != nil {
		p.cleanup()
		return err
	}
	done := make(chan struct{})
	p.run = run
	p.done = done
	p.stopped.Store(false)

	go func(run running, done chan struct{}) {
		defer close(done)
		defer p.cleanup()
		fmt.Println(p.path, ":", "process started, waiting for it to end")
		_ = run.Wait()
		if !p.stopped.Load() {
			fmt.Println("Extra process exited unexpectedly")
		}
	}(run, done)
	return nil
}

func (p *Process) Stop() {
	p.stopped.Store(true)
	if p.run != nil {
		_ = p.run.Kill()
	}
	if p.done != nil {
		select {
		case <-p.done:
		case <-time.After(stopWaitTimeout):
		}
	}
	p.cleanup()
}

func newCmd(path string, args []string, noOut bool) *exec.Cmd {
	cmd := exec.Command(path, args...)
	cmd.Stdout = &pipeLogger{prefix: extraCorePrefix, noOut: noOut}
	cmd.Stderr = &pipeLogger{prefix: extraCorePrefix, noOut: noOut}
	cmd.Env = childEnv()
	return cmd
}

// Safe to call repeatedly and from multiple goroutines; unlink does not traverse a final symlink.
func (p *Process) cleanup() {
	p.cleanupOnce.Do(func() {
		if p.cleanupPath != "" {
			_ = os.RemoveAll(p.cleanupPath)
		}
	})
}

// Returns (configPath, cleanupPath): what the extra process reads, and what Process must remove afterwards.
func CreateExtraConfig(content string) (string, string, error) {
	suffix := ".conf"
	trimmed := strings.TrimSpace(content)
	if json.Valid([]byte(trimmed)) || strings.HasPrefix(trimmed, "{") {
		suffix = ".json"
	} else if strings.Contains(trimmed, "socks-listen") || strings.Contains(trimmed, "tun-addr") || strings.Contains(trimmed, "# yamabiko") {
		suffix = ".toml"
	}
	f, cleanupPath, err := createSecureConfigFile(suffix)
	if err != nil {
		return "", "", err
	}
	configPath := f.Name()

	fail := func(e error) (string, string, error) {
		_ = f.Close()
		_ = os.RemoveAll(cleanupPath)
		return "", "", e
	}

	if _, err = f.WriteString(content); err != nil {
		return fail(err)
	}
	// Done on the fd, before Close, so a path swap cannot redirect this privileged chmod (TOCTOU).
	if err = makeConfigReadable(f); err != nil {
		return fail(err)
	}
	if err = f.Close(); err != nil {
		_ = os.RemoveAll(cleanupPath)
		return "", "", err
	}
	return configPath, cleanupPath, nil
}

func childEnv() []string {
	parent := os.Environ()
	out := make([]string, 0, len(parent))
	for _, kv := range parent {
		if name, _, ok := strings.Cut(kv, "="); ok && strings.HasPrefix(strings.ToUpper(name), "THRONE") {
			continue
		}
		out = append(out, kv)
	}
	return out
}
