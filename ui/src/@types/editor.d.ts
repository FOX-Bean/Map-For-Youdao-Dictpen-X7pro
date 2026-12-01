declare module 'editor' {
    export class Shell {
        static exec(cmd: string): Promise<string>;
    }
}