import type { Config } from '@jest/types'

const config: Config.InitialOptions = {
  testEnvironment: 'node',
  coveragePathIgnorePatterns: ['/build/', '/node_modules/', 'tests'],
  coverageDirectory: '<rootDir>/coverage/',
  testMatch: ['<rootDir>/tests/**/*.test.ts'],
  transform: {
    '^.+\\.tsx?$': ['ts-jest', { tsconfig: 'tsconfig.test.json' }],
  },
  roots: ['<rootDir>'],
}

export default config
